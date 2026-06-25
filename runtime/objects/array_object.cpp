/*
 * Veyra Runtime - Array Object Implementation
 */

#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/heap.h"
#include "veyra_runtime/runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Internal array object layout                                              */
/* ========================================================================= */

typedef struct veyra_runtime_array_object {
    veyra_runtime_object base;
    uint32_t element_type_id;
    size_t size;
    size_t capacity;
    veyra_value* elements;
} veyra_runtime_array_object;

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static size_t
veyra_array_object_compute_size_bytes(
    const veyra_runtime_array_object* object) {
    if (object == NULL) {
        return sizeof(veyra_runtime_array_object);
    }

    return sizeof(veyra_runtime_array_object) +
           (object->capacity * sizeof(veyra_value));
}

static void
veyra_array_object_refresh_size(
    veyra_runtime_array_object* object) {
    if (object == NULL) {
        return;
    }

    veyra_object_set_size_in_bytes(
        &object->base,
        veyra_array_object_compute_size_bytes(object));
}

static int
veyra_array_object_reserve_internal(
    veyra_runtime_array_object* object,
    size_t new_capacity) {
    veyra_runtime_context* context = NULL;
    veyra_runtime_heap* heap = NULL;
    veyra_value* new_elements = NULL;

    if (object == NULL) {
        return 0;
    }

    if (new_capacity <= object->capacity) {
        return 1;
    }

    context = veyra_object_get_owner_context(&object->base);
    if (context == NULL) {
        return 0;
    }

    heap = veyra_runtime_get_heap(context);
    if (heap == NULL) {
        return 0;
    }

    new_elements = (veyra_value*)veyra_heap_realloc(
        heap,
        object->elements,
        object->capacity * sizeof(veyra_value),
        new_capacity * sizeof(veyra_value),
        sizeof(void*));

    if (new_elements == NULL) {
        return 0;
    }

    if (new_capacity > object->capacity) {
        size_t i = object->capacity;
        for (; i < new_capacity; ++i) {
            new_elements[i] = veyra_value_make_void();
        }
    }

    object->elements = new_elements;
    object->capacity = new_capacity;
    veyra_array_object_refresh_size(object);
    return 1;
}

static void
veyra_array_object_clear_references(
    veyra_runtime_array_object* object) {
    size_t i = 0u;

    if (object == NULL || object->elements == NULL) {
        return;
    }

    for (i = 0; i < object->size; ++i) {
        if (veyra_value_is_reference(&object->elements[i])) {
            veyra_value_clear(&object->elements[i]);
        }
    }
}

/* ========================================================================= */
/* Public-like runtime-local constructors                                    */
/* ========================================================================= */

extern "C" veyra_runtime_array_object*
veyra_array_object_create(
    veyra_runtime_context* context,
    uint32_t element_type_id,
    size_t initial_size) {
    veyra_runtime_heap* heap = NULL;
    veyra_runtime_array_object* object = NULL;
    size_t i = 0u;

    if (context == NULL) {
        return NULL;
    }

    heap = veyra_runtime_get_heap(context);
    if (heap == NULL) {
        return NULL;
    }

    object = (veyra_runtime_array_object*)veyra_heap_alloc(
        heap,
        sizeof(veyra_runtime_array_object),
        sizeof(void*));

    if (object == NULL) {
        return NULL;
    }

    veyra_object_init(&object->base, VEYRA_OBJECT_KIND_ARRAY);
    veyra_object_set_owner_context(&object->base, context);

    object->element_type_id = element_type_id;
    object->size = initial_size;
    object->capacity = initial_size;
    object->elements = NULL;

    if (initial_size != 0u) {
        object->elements = (veyra_value*)veyra_heap_alloc(
            heap,
            initial_size * sizeof(veyra_value),
            sizeof(void*));

        if (object->elements == NULL) {
            veyra_heap_free(
                heap,
                object,
                sizeof(veyra_runtime_array_object),
                sizeof(void*));
            return NULL;
        }

        for (i = 0; i < initial_size; ++i) {
            object->elements[i] = veyra_value_make_void();
        }
    }

    veyra_array_object_refresh_size(object);

    if (!veyra_heap_status_success(
            veyra_heap_register_object(
                heap,
                &object->base,
                veyra_object_get_size_in_bytes(&object->base)))) {
        if (object->elements != NULL) {
            veyra_heap_free(
                heap,
                object->elements,
                initial_size * sizeof(veyra_value),
                sizeof(void*));
        }
        veyra_heap_free(
            heap,
            object,
            sizeof(veyra_runtime_array_object),
            sizeof(void*));
        return NULL;
    }

    return object;
}

extern "C" void
veyra_array_object_destroy(
    veyra_runtime_array_object* object) {
    veyra_runtime_context* context = NULL;
    veyra_runtime_heap* heap = NULL;

    if (object == NULL) {
        return;
    }

    context = veyra_object_get_owner_context(&object->base);
    heap = (context != NULL) ? veyra_runtime_get_heap(context) : NULL;

    veyra_array_object_clear_references(object);

    if (heap != NULL) {
        (void)veyra_heap_unregister_object(heap, &object->base);

        if (object->elements != NULL) {
            veyra_heap_free(
                heap,
                object->elements,
                object->capacity * sizeof(veyra_value),
                sizeof(void*));
        }

        veyra_heap_free(
            heap,
            object,
            sizeof(veyra_runtime_array_object),
            sizeof(void*));
    }
}

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

extern "C" uint32_t
veyra_array_object_element_type_id(
    const veyra_runtime_array_object* object) {
    return object != NULL ? object->element_type_id : 0u;
}

extern "C" void
veyra_array_object_set_element_type_id(
    veyra_runtime_array_object* object,
    uint32_t element_type_id) {
    if (object == NULL) {
        return;
    }

    object->element_type_id = element_type_id;
}

extern "C" size_t
veyra_array_object_size(
    const veyra_runtime_array_object* object) {
    return object != NULL ? object->size : 0u;
}

extern "C" size_t
veyra_array_object_capacity(
    const veyra_runtime_array_object* object) {
    return object != NULL ? object->capacity : 0u;
}

extern "C" int
veyra_array_object_empty(
    const veyra_runtime_array_object* object) {
    return object == NULL || object->size == 0u;
}

extern "C" const veyra_value*
veyra_array_object_data(
    const veyra_runtime_array_object* object) {
    return object != NULL ? object->elements : NULL;
}

extern "C" veyra_value*
veyra_array_object_data_mut(
    veyra_runtime_array_object* object) {
    return object != NULL ? object->elements : NULL;
}

extern "C" const veyra_value*
veyra_array_object_get(
    const veyra_runtime_array_object* object,
    size_t index) {
    if (object == NULL || index >= object->size || object->elements == NULL) {
        return NULL;
    }

    return &object->elements[index];
}

extern "C" int
veyra_array_object_set(
    veyra_runtime_array_object* object,
    size_t index,
    const veyra_value* value) {
    if (object == NULL || value == NULL) {
        return 0;
    }

    if (index >= object->size || object->elements == NULL) {
        return 0;
    }

    object->elements[index] = *value;
    return 1;
}

/* ========================================================================= */
/* Capacity / mutation                                                       */
/* ========================================================================= */

extern "C" int
veyra_array_object_reserve(
    veyra_runtime_array_object* object,
    size_t new_capacity) {
    return veyra_array_object_reserve_internal(object, new_capacity);
}

extern "C" int
veyra_array_object_resize(
    veyra_runtime_array_object* object,
    size_t new_size) {
    size_t i = 0u;

    if (object == NULL) {
        return 0;
    }

    if (new_size > object->capacity) {
        size_t target_capacity = object->capacity == 0u ? 4u : object->capacity;
        while (target_capacity < new_size) {
            target_capacity *= 2u;
        }

        if (!veyra_array_object_reserve_internal(object, target_capacity)) {
            return 0;
        }
    }

    if (new_size > object->size && object->elements != NULL) {
        for (i = object->size; i < new_size; ++i) {
            object->elements[i] = veyra_value_make_void();
        }
    } else if (new_size < object->size && object->elements != NULL) {
        for (i = new_size; i < object->size; ++i) {
            if (veyra_value_is_reference(&object->elements[i])) {
                veyra_value_clear(&object->elements[i]);
            }
        }
    }

    object->size = new_size;
    return 1;
}

extern "C" int
veyra_array_object_push(
    veyra_runtime_array_object* object,
    const veyra_value* value) {
    if (object == NULL || value == NULL) {
        return 0;
    }

    if (!veyra_array_object_resize(object, object->size + 1u)) {
        return 0;
    }

    object->elements[object->size - 1u] = *value;
    return 1;
}

extern "C" int
veyra_array_object_pop(
    veyra_runtime_array_object* object,
    veyra_value* out_value) {
    if (object == NULL || object->size == 0u || object->elements == NULL) {
        return 0;
    }

    if (out_value != NULL) {
        *out_value = object->elements[object->size - 1u];
    }

    if (veyra_value_is_reference(&object->elements[object->size - 1u])) {
        veyra_value_clear(&object->elements[object->size - 1u]);
    }

    object->size -= 1u;
    return 1;
}

extern "C" void
veyra_array_object_clear(
    veyra_runtime_array_object* object) {
    if (object == NULL) {
        return;
    }

    (void)veyra_array_object_resize(object, 0u);
}

/* ========================================================================= */
/* Value bridge helpers                                                      */
/* ========================================================================= */

extern "C" veyra_value
veyra_array_object_as_value(
    veyra_runtime_array_object* object) {
    if (object == NULL) {
        return veyra_value_make_null();
    }

    return veyra_value_make_object((veyra_runtime_object*)object);
}

extern "C" veyra_runtime_array_object*
veyra_value_as_array_object(
    const veyra_value* value) {
    veyra_runtime_object* object = NULL;

    if (value == NULL) {
        return NULL;
    }

    if (value->kind != VEYRA_VALUE_KIND_OBJECT_REF) {
        return NULL;
    }

    object = veyra_value_as_object(value);
    if (object == NULL || veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ARRAY) {
        return NULL;
    }

    return (veyra_runtime_array_object*)object;
}