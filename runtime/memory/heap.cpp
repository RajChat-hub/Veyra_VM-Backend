/*
 * Veyra Runtime - Heap Implementation
 */

#include "veyra_runtime/heap.h"
#include "veyra_runtime/object.h"

#include <string.h>

/* ========================================================================= */
/* Internal heap structure                                                   */
/* ========================================================================= */

typedef struct veyra_heap_object_node {
    veyra_runtime_object* object;
    size_t object_size;
    struct veyra_heap_object_node* next;
} veyra_heap_object_node;

struct veyra_runtime_heap {
    veyra_heap_config config;
    veyra_heap_stats stats;
    veyra_runtime_context* owner_context;
    veyra_heap_object_node* objects;
    size_t threshold_bytes;
};

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static const veyra_allocator*
veyra_heap_allocator(const veyra_runtime_heap* heap) {
    if (heap != NULL && heap->config.allocator != NULL) {
        return heap->config.allocator;
    }
    return veyra_default_allocator();
}

static size_t
veyra_heap_effective_alignment(size_t alignment) {
    if (!veyra_is_power_of_two(alignment) || alignment == 0) {
        return sizeof(void*);
    }
    return alignment;
}

static size_t
veyra_heap_next_threshold(const veyra_runtime_heap* heap) {
    size_t base = 0;
    uint32_t growth = 200u;

    if (heap != NULL) {
        base = (size_t)heap->stats.bytes_allocated;
        growth = heap->config.growth_factor_percent;
    }

    if (base == 0) {
        base = 1024u * 1024u;
    }

    if (growth < 100u) {
        growth = 100u;
    }

    return (base * (size_t)growth) / 100u;
}

static veyra_heap_object_node*
veyra_heap_find_node(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object,
    veyra_heap_object_node** out_prev) {
    veyra_heap_object_node* prev = NULL;
    veyra_heap_object_node* node = NULL;

    if (out_prev != NULL) {
        *out_prev = NULL;
    }

    if (heap == NULL || object == NULL) {
        return NULL;
    }

    node = heap->objects;
    while (node != NULL) {
        if (node->object == object) {
            if (out_prev != NULL) {
                *out_prev = prev;
            }
            return node;
        }
        prev = node;
        node = node->next;
    }

    return NULL;
}

static void
veyra_heap_stats_add_object(
    veyra_runtime_heap* heap,
    size_t object_size) {
    if (heap == NULL) {
        return;
    }

    heap->stats.object_count += 1u;
    heap->stats.bytes_allocated += (uint64_t)object_size;

    if (heap->stats.bytes_allocated > heap->stats.bytes_peak) {
        heap->stats.bytes_peak = heap->stats.bytes_allocated;
    }
}

static void
veyra_heap_stats_remove_object(
    veyra_runtime_heap* heap,
    size_t object_size) {
    if (heap == NULL) {
        return;
    }

    if (heap->stats.object_count > 0u) {
        heap->stats.object_count -= 1u;
    }

    if (heap->stats.bytes_allocated >= (uint64_t)object_size) {
        heap->stats.bytes_allocated -= (uint64_t)object_size;
    } else {
        heap->stats.bytes_allocated = 0u;
    }

    heap->stats.reclaimed_objects += 1u;
    heap->stats.reclaimed_bytes += (uint64_t)object_size;
}

static void
veyra_heap_zero_if_needed(
    const veyra_runtime_heap* heap,
    void* ptr,
    size_t size) {
    if (heap == NULL || ptr == NULL || size == 0u) {
        return;
    }

    if (veyra_heap_flag_is_set(heap->config.flags, VEYRA_HEAP_FLAG_ZERO_INITIALIZE)) {
        memset(ptr, 0, size);
    }
}

/* ========================================================================= */
/* Heap lifecycle                                                            */
/* ========================================================================= */

veyra_heap_status
veyra_heap_create(
    veyra_runtime_heap** out_heap,
    const veyra_heap_config* config) {
    veyra_runtime_heap* heap = NULL;
    const veyra_allocator* allocator = NULL;

    if (out_heap == NULL) {
        return VEYRA_HEAP_STATUS_INVALID_ARGUMENT;
    }

    *out_heap = NULL;

    allocator = (config != NULL && config->allocator != NULL)
        ? config->allocator
        : veyra_default_allocator();

    heap = (veyra_runtime_heap*)veyra_alloc(
        allocator,
        sizeof(veyra_runtime_heap),
        sizeof(void*));

    if (heap == NULL) {
        return VEYRA_HEAP_STATUS_OUT_OF_MEMORY;
    }

    memset(heap, 0, sizeof(*heap));

    if (config != NULL) {
        heap->config = *config;
    } else {
        heap->config.allocator = allocator;
        heap->config.initial_threshold_bytes = 1024u * 1024u;
        heap->config.growth_factor_percent = 200u;
        heap->config.flags = (uint32_t)VEYRA_HEAP_FLAG_AUTO_COLLECT |
                             (uint32_t)VEYRA_HEAP_FLAG_TRACK_STATS;
        heap->config.reserved0 = 0u;
        heap->config.reserved1 = 0u;
    }

    if (heap->config.allocator == NULL) {
        heap->config.allocator = allocator;
    }
    if (heap->config.initial_threshold_bytes == 0u) {
        heap->config.initial_threshold_bytes = 1024u * 1024u;
    }
    if (heap->config.growth_factor_percent == 0u) {
        heap->config.growth_factor_percent = 200u;
    }

    memset(&heap->stats, 0, sizeof(heap->stats));
    heap->owner_context = NULL;
    heap->objects = NULL;
    heap->threshold_bytes = heap->config.initial_threshold_bytes;

    *out_heap = heap;
    return VEYRA_HEAP_STATUS_OK;
}

void
veyra_heap_destroy(
    veyra_runtime_heap* heap) {
    if (heap == NULL) {
        return;
    }

    veyra_heap_reset(heap);

    veyra_free(
        veyra_heap_allocator(heap),
        heap,
        sizeof(veyra_runtime_heap),
        sizeof(void*));
}

void
veyra_heap_reset(
    veyra_runtime_heap* heap) {
    veyra_heap_object_node* node = NULL;

    if (heap == NULL) {
        return;
    }

    node = heap->objects;
    while (node != NULL) {
        veyra_heap_object_node* next = node->next;

        if (node->object != NULL) {
            veyra_object_set_gc_next(node->object, NULL);
            veyra_object_clear_flag(node->object, VEYRA_OBJECT_FLAG_MARKED);
            veyra_object_clear_flag(node->object, VEYRA_OBJECT_FLAG_MANAGED);

            veyra_heap_free(
                heap,
                node->object,
                node->object_size,
                sizeof(void*));
        }

        veyra_free(
            veyra_heap_allocator(heap),
            node,
            sizeof(veyra_heap_object_node),
            sizeof(void*));

        node = next;
    }

    heap->objects = NULL;
    memset(&heap->stats, 0, sizeof(heap->stats));
    heap->threshold_bytes = heap->config.initial_threshold_bytes;
}

/* ========================================================================= */
/* Heap configuration / owner                                                */
/* ========================================================================= */

veyra_heap_status
veyra_heap_set_owner_context(
    veyra_runtime_heap* heap,
    veyra_runtime_context* context) {
    if (heap == NULL) {
        return VEYRA_HEAP_STATUS_INVALID_ARGUMENT;
    }

    heap->owner_context = context;
    return VEYRA_HEAP_STATUS_OK;
}

veyra_runtime_context*
veyra_heap_get_owner_context(
    veyra_runtime_heap* heap) {
    return heap != NULL ? heap->owner_context : NULL;
}

const veyra_runtime_context*
veyra_heap_get_owner_context_const(
    const veyra_runtime_heap* heap) {
    return heap != NULL ? heap->owner_context : NULL;
}

const veyra_heap_config*
veyra_heap_get_config(
    const veyra_runtime_heap* heap) {
    return heap != NULL ? &heap->config : NULL;
}

veyra_heap_status
veyra_heap_get_stats(
    const veyra_runtime_heap* heap,
    veyra_heap_stats* out_stats) {
    if (heap == NULL || out_stats == NULL) {
        return VEYRA_HEAP_STATUS_INVALID_ARGUMENT;
    }

    *out_stats = heap->stats;
    return VEYRA_HEAP_STATUS_OK;
}

/* ========================================================================= */
/* Raw allocation interface                                                  */
/* ========================================================================= */

void*
veyra_heap_alloc(
    veyra_runtime_heap* heap,
    size_t size,
    size_t alignment) {
    void* ptr = NULL;

    if (heap == NULL || size == 0u) {
        return NULL;
    }

    alignment = veyra_heap_effective_alignment(alignment);
    ptr = veyra_alloc(veyra_heap_allocator(heap), size, alignment);
    veyra_heap_zero_if_needed(heap, ptr, size);
    return ptr;
}

void*
veyra_heap_realloc(
    veyra_runtime_heap* heap,
    void* ptr,
    size_t old_size,
    size_t new_size,
    size_t alignment) {
    if (heap == NULL) {
        return NULL;
    }

    alignment = veyra_heap_effective_alignment(alignment);
    return veyra_realloc(
        veyra_heap_allocator(heap),
        ptr,
        old_size,
        new_size,
        alignment);
}

void
veyra_heap_free(
    veyra_runtime_heap* heap,
    void* ptr,
    size_t size,
    size_t alignment) {
    if (heap == NULL || ptr == NULL) {
        return;
    }

    alignment = veyra_heap_effective_alignment(alignment);
    veyra_free(veyra_heap_allocator(heap), ptr, size, alignment);
}

/* ========================================================================= */
/* Managed object registration                                               */
/* ========================================================================= */

veyra_heap_status
veyra_heap_register_object(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object,
    size_t object_size) {
    veyra_heap_object_node* node = NULL;

    if (heap == NULL || object == NULL || object_size == 0u) {
        return VEYRA_HEAP_STATUS_INVALID_ARGUMENT;
    }

    if (veyra_heap_find_node(heap, object, NULL) != NULL) {
        return VEYRA_HEAP_STATUS_INVALID_STATE;
    }

    node = (veyra_heap_object_node*)veyra_alloc(
        veyra_heap_allocator(heap),
        sizeof(veyra_heap_object_node),
        sizeof(void*));

    if (node == NULL) {
        return VEYRA_HEAP_STATUS_OUT_OF_MEMORY;
    }

    node->object = object;
    node->object_size = object_size;
    node->next = heap->objects;
    heap->objects = node;

    veyra_object_set_owner_context(object, heap->owner_context);
    veyra_object_set_size_in_bytes(object, object_size);
    veyra_object_add_flag(object, VEYRA_OBJECT_FLAG_MANAGED);
    veyra_object_set_gc_next(object, NULL);

    veyra_heap_stats_add_object(heap, object_size);

    if (veyra_heap_flag_is_set(heap->config.flags, VEYRA_HEAP_FLAG_AUTO_COLLECT) &&
        veyra_heap_should_collect(heap)) {
        (void)veyra_heap_collect(heap);
    }

    return VEYRA_HEAP_STATUS_OK;
}

veyra_heap_status
veyra_heap_unregister_object(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object) {
    veyra_heap_object_node* prev = NULL;
    veyra_heap_object_node* node = NULL;

    if (heap == NULL || object == NULL) {
        return VEYRA_HEAP_STATUS_INVALID_ARGUMENT;
    }

    node = veyra_heap_find_node(heap, object, &prev);
    if (node == NULL) {
        return VEYRA_HEAP_STATUS_NOT_FOUND;
    }

    if (prev != NULL) {
        prev->next = node->next;
    } else {
        heap->objects = node->next;
    }

    veyra_object_clear_flag(object, VEYRA_OBJECT_FLAG_MANAGED);
    veyra_object_clear_flag(object, VEYRA_OBJECT_FLAG_MARKED);
    veyra_object_set_gc_next(object, NULL);

    veyra_heap_stats_remove_object(heap, node->object_size);

    veyra_free(
        veyra_heap_allocator(heap),
        node,
        sizeof(veyra_heap_object_node),
        sizeof(void*));

    heap->threshold_bytes = veyra_heap_next_threshold(heap);
    return VEYRA_HEAP_STATUS_OK;
}

/* ========================================================================= */
/* GC / root operations                                                      */
/* ========================================================================= */

veyra_heap_status
veyra_heap_mark_object(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object) {
    (void)heap;

    if (object == NULL) {
        return VEYRA_HEAP_STATUS_INVALID_ARGUMENT;
    }

    veyra_object_mark(object);
    return VEYRA_HEAP_STATUS_OK;
}

uint64_t
veyra_heap_collect(
    veyra_runtime_heap* heap) {
    veyra_heap_object_node* prev = NULL;
    veyra_heap_object_node* node = NULL;
    uint64_t reclaimed = 0u;

    if (heap == NULL) {
        return 0u;
    }

    node = heap->objects;
    while (node != NULL) {
        veyra_heap_object_node* next = node->next;

        if (node->object == NULL || !veyra_object_is_marked(node->object)) {
            if (prev != NULL) {
                prev->next = next;
            } else {
                heap->objects = next;
            }

            if (node->object != NULL) {
                veyra_object_clear_flag(node->object, VEYRA_OBJECT_FLAG_MANAGED);
                veyra_object_set_gc_next(node->object, NULL);
                veyra_heap_free(heap, node->object, node->object_size, sizeof(void*));
                reclaimed += 1u;
                veyra_heap_stats_remove_object(heap, node->object_size);
            }

            veyra_free(
                veyra_heap_allocator(heap),
                node,
                sizeof(veyra_heap_object_node),
                sizeof(void*));
        } else {
            veyra_object_unmark(node->object);
            prev = node;
        }

        node = next;
    }

    heap->stats.collection_count += 1u;
    heap->threshold_bytes = veyra_heap_next_threshold(heap);

    return reclaimed;
}

int
veyra_heap_should_collect(
    const veyra_runtime_heap* heap) {
    if (heap == NULL) {
        return 0;
    }

    return (size_t)heap->stats.bytes_allocated >= heap->threshold_bytes;
}

size_t
veyra_heap_threshold_bytes(
    const veyra_runtime_heap* heap) {
    return heap != NULL ? heap->threshold_bytes : 0u;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

int
veyra_heap_is_valid(
    const veyra_runtime_heap* heap) {
    return heap != NULL;
}