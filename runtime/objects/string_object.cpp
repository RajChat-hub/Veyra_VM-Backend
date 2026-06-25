/*
 * Veyra Runtime - String Object Implementation
 */

#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/heap.h"
#include "veyra_runtime/alloc.h"
#include "veyra_runtime/runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Internal string object layout                                             */
/* ========================================================================= */

typedef struct veyra_runtime_string_object {
    veyra_runtime_object base;
    size_t length;
    char* data;
} veyra_runtime_string_object;

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static const veyra_allocator*
veyra_string_allocator_from_object(
    const veyra_runtime_string_object* object) {
    const veyra_runtime_context* context = NULL;
    const veyra_runtime_heap* heap = NULL;
    const veyra_heap_config* config = NULL;

    if (object == NULL) {
        return veyra_default_allocator();
    }

    context = veyra_object_get_owner_context_const(&object->base);
    if (context == NULL) {
        return veyra_default_allocator();
    }

    heap = veyra_runtime_get_heap_const(context);
    if (heap == NULL) {
        return veyra_default_allocator();
    }

    config = veyra_heap_get_config(heap);
    if (config == NULL || config->allocator == NULL) {
        return veyra_default_allocator();
    }

    return config->allocator;
}

static size_t
veyra_cstr_length(const char* text) {
    size_t len = 0u;

    if (text == NULL) {
        return 0u;
    }

    while (text[len] != '\0') {
        ++len;
    }

    return len;
}

static int
veyra_string_update_size(
    veyra_runtime_string_object* object) {
    if (object == NULL) {
        return 0;
    }

    veyra_object_set_size_in_bytes(
        &object->base,
        sizeof(veyra_runtime_string_object) + object->length + 1u);

    return 1;
}

/* ========================================================================= */
/* Public-like runtime-local constructors                                    */
/* ========================================================================= */

extern "C" veyra_runtime_string_object*
veyra_string_object_create(
    veyra_runtime_context* context,
    const char* text) {
    veyra_runtime_heap* heap = NULL;
    veyra_runtime_string_object* object = NULL;
    size_t length = 0u;

    if (context == NULL) {
        return NULL;
    }

    heap = veyra_runtime_get_heap(context);
    if (heap == NULL) {
        return NULL;
    }

    object = (veyra_runtime_string_object*)veyra_heap_alloc(
        heap,
        sizeof(veyra_runtime_string_object),
        sizeof(void*));

    if (object == NULL) {
        return NULL;
    }

    veyra_object_init(&object->base, VEYRA_OBJECT_KIND_STRING);
    veyra_object_set_owner_context(&object->base, context);

    object->length = 0u;
    object->data = NULL;

    if (text != NULL) {
        length = veyra_cstr_length(text);

        object->data = (char*)veyra_heap_alloc(
            heap,
            length + 1u,
            sizeof(char));

        if (object->data == NULL) {
            veyra_heap_free(
                heap,
                object,
                sizeof(veyra_runtime_string_object),
                sizeof(void*));
            return NULL;
        }

        memcpy(object->data, text, length);
        object->data[length] = '\0';
        object->length = length;
    }

    veyra_string_update_size(object);

    if (!veyra_heap_status_success(
            veyra_heap_register_object(
                heap,
                &object->base,
                veyra_object_get_size_in_bytes(&object->base)))) {
        if (object->data != NULL) {
            veyra_heap_free(heap, object->data, object->length + 1u, sizeof(char));
        }
        veyra_heap_free(
            heap,
            object,
            sizeof(veyra_runtime_string_object),
            sizeof(void*));
        return NULL;
    }

    return object;
}

extern "C" void
veyra_string_object_destroy(
    veyra_runtime_string_object* object) {
    veyra_runtime_context* context = NULL;
    veyra_runtime_heap* heap = NULL;
    const veyra_allocator* allocator = NULL;

    if (object == NULL) {
        return;
    }

    context = veyra_object_get_owner_context(&object->base);
    allocator = veyra_string_allocator_from_object(object);

    if (context != NULL) {
        heap = veyra_runtime_get_heap(context);
    }

    if (heap != NULL) {
        (void)veyra_heap_unregister_object(heap, &object->base);

        if (object->data != NULL) {
            veyra_heap_free(heap, object->data, object->length + 1u, sizeof(char));
        }

        veyra_heap_free(
            heap,
            object,
            sizeof(veyra_runtime_string_object),
            sizeof(void*));
    } else {
        if (object->data != NULL) {
            veyra_free(allocator, object->data, object->length + 1u, sizeof(char));
        }

        veyra_free(
            allocator,
            object,
            sizeof(veyra_runtime_string_object),
            sizeof(void*));
    }
}

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

extern "C" const char*
veyra_string_object_data(
    const veyra_runtime_string_object* object) {
    if (object == NULL || object->data == NULL) {
        return "";
    }

    return object->data;
}

extern "C" size_t
veyra_string_object_length(
    const veyra_runtime_string_object* object) {
    return object != NULL ? object->length : 0u;
}

extern "C" int
veyra_string_object_empty(
    const veyra_runtime_string_object* object) {
    return object == NULL || object->length == 0u;
}

extern "C" int
veyra_string_object_set(
    veyra_runtime_string_object* object,
    const char* text) {
    veyra_runtime_context* context = NULL;
    veyra_runtime_heap* heap = NULL;
    size_t new_length = 0u;
    char* new_data = NULL;

    if (object == NULL) {
        return 0;
    }

    context = veyra_object_get_owner_context(&object->base);
    heap = (context != NULL) ? veyra_runtime_get_heap(context) : NULL;

    new_length = veyra_cstr_length(text);

    if (heap != NULL) {
        new_data = (char*)veyra_heap_realloc(
            heap,
            object->data,
            object->length + 1u,
            new_length + 1u,
            sizeof(char));
    } else {
        new_data = (char*)veyra_realloc(
            veyra_string_allocator_from_object(object),
            object->data,
            object->length + 1u,
            new_length + 1u,
            sizeof(char));
    }

    if (new_data == NULL && new_length != 0u) {
        return 0;
    }

    object->data = new_data;
    object->length = new_length;

    if (object->data != NULL) {
        if (text != NULL && new_length != 0u) {
            memcpy(object->data, text, new_length);
        }
        object->data[new_length] = '\0';
    }

    veyra_string_update_size(object);
    return 1;
}

extern "C" void
veyra_string_object_clear(
    veyra_runtime_string_object* object) {
    if (object == NULL) {
        return;
    }

    (void)veyra_string_object_set(object, "");
}

extern "C" int
veyra_string_object_equals(
    const veyra_runtime_string_object* lhs,
    const veyra_runtime_string_object* rhs) {
    if (lhs == rhs) {
        return 1;
    }

    if (lhs == NULL || rhs == NULL) {
        return 0;
    }

    if (lhs->length != rhs->length) {
        return 0;
    }

    if (lhs->length == 0u) {
        return 1;
    }

    return memcmp(lhs->data, rhs->data, lhs->length) == 0;
}

/* ========================================================================= */
/* Value bridge helpers                                                      */
/* ========================================================================= */

extern "C" veyra_value
veyra_string_object_as_value(
    veyra_runtime_string_object* object) {
    if (object == NULL) {
        return veyra_value_make_null();
    }

    return veyra_value_make_string((veyra_runtime_object*)object);
}

extern "C" veyra_runtime_string_object*
veyra_value_as_string_object(
    const veyra_value* value) {
    if (value == NULL) {
        return NULL;
    }

    if (value->kind != VEYRA_VALUE_KIND_STRING_REF) {
        return NULL;
    }

    return (veyra_runtime_string_object*)veyra_value_as_object(value);
}
