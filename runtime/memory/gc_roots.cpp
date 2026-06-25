/*
 * Veyra Runtime - GC Roots
 *
 * Root registration and traversal helpers used by the runtime heap and
 * execution context.
 */

#include "veyra_runtime/runtime.h"
#include "veyra_runtime/heap.h"
#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Internal root set structures                                              */
/* ========================================================================= */

typedef struct veyra_gc_root_entry {
    veyra_runtime_object* object;
    uint32_t flags;
} veyra_gc_root_entry;

typedef struct veyra_gc_root_set {
    const veyra_allocator* allocator;
    veyra_gc_root_entry* entries;
    size_t count;
    size_t capacity;
} veyra_gc_root_set;

/* ========================================================================= */
/* Internal runtime context view                                             */
/* ========================================================================= */

struct veyra_runtime_context {
    veyra_runtime_config config;
    veyra_runtime_stats stats;
    veyra_runtime_heap* heap;
    veyra_extern_registry* extern_registry;
    veyra_gc_root_set roots;
    uint32_t initialized;
    void* panic_handler;
    void* panic_user_data;
};

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static const veyra_allocator*
veyra_gc_roots_allocator(const veyra_runtime_context* context) {
    if (context != NULL && context->roots.allocator != NULL) {
        return context->roots.allocator;
    }

    if (context != NULL && context->config.allocator != NULL) {
        return context->config.allocator;
    }

    return veyra_default_allocator();
}

static int
veyra_gc_roots_reserve(
    veyra_runtime_context* context,
    size_t new_capacity) {
    veyra_gc_root_entry* new_entries = NULL;
    size_t old_size = 0;
    size_t new_size = 0;

    if (context == NULL) {
        return 0;
    }

    if (new_capacity <= context->roots.capacity) {
        return 1;
    }

    old_size = context->roots.capacity * sizeof(veyra_gc_root_entry);
    new_size = new_capacity * sizeof(veyra_gc_root_entry);

    new_entries = (veyra_gc_root_entry*)veyra_realloc(
        veyra_gc_roots_allocator(context),
        context->roots.entries,
        old_size,
        new_size,
        sizeof(void*));

    if (new_entries == NULL) {
        return 0;
    }

    if (new_capacity > context->roots.capacity) {
        const size_t added_count = new_capacity - context->roots.capacity;
        memset(
            new_entries + context->roots.capacity,
            0,
            added_count * sizeof(veyra_gc_root_entry));
    }

    context->roots.entries = new_entries;
    context->roots.capacity = new_capacity;
    return 1;
}

static ptrdiff_t
veyra_gc_roots_find_index(
    const veyra_runtime_context* context,
    const veyra_runtime_object* object) {
    size_t i = 0;

    if (context == NULL || object == NULL) {
        return -1;
    }

    for (i = 0; i < context->roots.count; ++i) {
        if (context->roots.entries[i].object == object) {
            return (ptrdiff_t)i;
        }
    }

    return -1;
}

static void
veyra_gc_roots_compact(
    veyra_runtime_context* context,
    size_t index) {
    size_t i = 0;

    if (context == NULL || index >= context->roots.count) {
        return;
    }

    for (i = index + 1; i < context->roots.count; ++i) {
        context->roots.entries[i - 1] = context->roots.entries[i];
    }

    if (context->roots.count > 0) {
        context->roots.count -= 1;
    }

    if (context->roots.entries != NULL && context->roots.count < context->roots.capacity) {
        memset(
            &context->roots.entries[context->roots.count],
            0,
            sizeof(veyra_gc_root_entry));
    }
}

static void
veyra_gc_mark_object_recursive(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object);

static void
veyra_gc_mark_value_recursive(
    veyra_runtime_heap* heap,
    const veyra_value* value) {
    if (value == NULL) {
        return;
    }

    if (!veyra_value_is_reference(value)) {
        return;
    }

    veyra_gc_mark_object_recursive(heap, veyra_value_as_object(value));
}

static void
veyra_gc_mark_object_payload(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object) {
    if (heap == NULL || object == NULL) {
        return;
    }

    switch (veyra_object_get_kind(object)) {
        case VEYRA_OBJECT_KIND_STRING:
            /* no interior object references */
            break;

        case VEYRA_OBJECT_KIND_ARRAY:
        case VEYRA_OBJECT_KIND_ENUM:
        case VEYRA_OBJECT_KIND_FUNCTION:
        case VEYRA_OBJECT_KIND_TYPE:
        case VEYRA_OBJECT_KIND_INVALID:
        default:
            /*
             * Public C runtime object layout does not expose payload structure
             * here. Object-specific scanners can be attached later in the
             * object implementations / type descriptors.
             */
            break;
    }
}

static void
veyra_gc_mark_object_recursive(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object) {
    if (heap == NULL || object == NULL) {
        return;
    }

    if (veyra_object_is_marked(object)) {
        return;
    }

    if (!veyra_heap_status_success(veyra_heap_mark_object(heap, object))) {
        return;
    }

    veyra_gc_mark_object_payload(heap, object);
}

static void
veyra_gc_roots_mark_all(veyra_runtime_context* context) {
    size_t i = 0;

    if (context == NULL || context->heap == NULL) {
        return;
    }

    for (i = 0; i < context->roots.count; ++i) {
        veyra_gc_mark_object_recursive(
            context->heap,
            context->roots.entries[i].object);
    }
}

/* ========================================================================= */
/* Public root management via runtime API                                    */
/* ========================================================================= */

extern "C" veyra_runtime_status
veyra_runtime_add_root(
    veyra_runtime_context* context,
    veyra_runtime_object* object) {
    size_t next_capacity = 0;

    if (context == NULL || object == NULL) {
        return VEYRA_RUNTIME_STATUS_INVALID_ARGUMENT;
    }

    if (!context->initialized) {
        return VEYRA_RUNTIME_STATUS_INVALID_STATE;
    }

    if (veyra_gc_roots_find_index(context, object) >= 0) {
        return VEYRA_RUNTIME_STATUS_OK;
    }

    if (context->roots.count == context->roots.capacity) {
        next_capacity = (context->roots.capacity == 0)
            ? 8u
            : (context->roots.capacity * 2u);

        if (!veyra_gc_roots_reserve(context, next_capacity)) {
            return VEYRA_RUNTIME_STATUS_OUT_OF_MEMORY;
        }
    }

    context->roots.entries[context->roots.count].object = object;
    context->roots.entries[context->roots.count].flags = 0u;
    context->roots.count += 1u;
    context->stats.root_count = (uint64_t)context->roots.count;

    return VEYRA_RUNTIME_STATUS_OK;
}

extern "C" veyra_runtime_status
veyra_runtime_remove_root(
    veyra_runtime_context* context,
    veyra_runtime_object* object) {
    ptrdiff_t index = -1;

    if (context == NULL || object == NULL) {
        return VEYRA_RUNTIME_STATUS_INVALID_ARGUMENT;
    }

    if (!context->initialized) {
        return VEYRA_RUNTIME_STATUS_INVALID_STATE;
    }

    index = veyra_gc_roots_find_index(context, object);
    if (index < 0) {
        return VEYRA_RUNTIME_STATUS_INVALID_ARGUMENT;
    }

    veyra_gc_roots_compact(context, (size_t)index);
    context->stats.root_count = (uint64_t)context->roots.count;

    return VEYRA_RUNTIME_STATUS_OK;
}

extern "C" void
veyra_runtime_clear_roots(
    veyra_runtime_context* context) {
    if (context == NULL) {
        return;
    }

    if (context->roots.entries != NULL && context->roots.capacity != 0u) {
        memset(
            context->roots.entries,
            0,
            context->roots.capacity * sizeof(veyra_gc_root_entry));
    }

    context->roots.count = 0u;
    context->stats.root_count = 0u;
}

extern "C" uint64_t
veyra_runtime_root_count(
    const veyra_runtime_context* context) {
    if (context == NULL) {
        return 0u;
    }

    return (uint64_t)context->roots.count;
}

/* ========================================================================= */
/* GC integration                                                            */
/* ========================================================================= */

extern "C" uint64_t
veyra_runtime_collect(
    veyra_runtime_context* context) {
    uint64_t reclaimed = 0u;

    if (context == NULL || !context->initialized || context->heap == NULL) {
        return 0u;
    }

    veyra_gc_roots_mark_all(context);
    reclaimed = veyra_heap_collect(context->heap);
    context->stats.collections += 1u;
    context->stats.root_count = (uint64_t)context->roots.count;

    return reclaimed;
}

extern "C" int
veyra_runtime_should_collect(
    const veyra_runtime_context* context) {
    if (context == NULL || context->heap == NULL) {
        return 0;
    }

    return veyra_heap_should_collect(context->heap);
}

/* ========================================================================= */
/* Optional local helpers for other runtime units                            */
/* ========================================================================= */

extern "C" void
veyra_gc_roots_init(
    veyra_runtime_context* context) {
    if (context == NULL) {
        return;
    }

    context->roots.allocator = veyra_gc_roots_allocator(context);
    context->roots.entries = NULL;
    context->roots.count = 0u;
    context->roots.capacity = 0u;
    context->stats.root_count = 0u;
}

extern "C" void
veyra_gc_roots_shutdown(
    veyra_runtime_context* context) {
    if (context == NULL) {
        return;
    }

    if (context->roots.entries != NULL) {
        veyra_free(
            veyra_gc_roots_allocator(context),
            context->roots.entries,
            context->roots.capacity * sizeof(veyra_gc_root_entry),
            sizeof(void*));
    }

    context->roots.entries = NULL;
    context->roots.count = 0u;
    context->roots.capacity = 0u;
    context->stats.root_count = 0u;
}