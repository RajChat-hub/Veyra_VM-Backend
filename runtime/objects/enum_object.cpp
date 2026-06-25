/*
 * Veyra Runtime - Enum Object Implementation
 */

#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/heap.h"
#include "veyra_runtime/runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Internal enum object layout                                               */
/* ========================================================================= */

typedef struct veyra_runtime_enum_object {
    veyra_runtime_object base;
    uint32_t enum_type_id;
    uint32_t variant_tag;
    size_t payload_size;
    size_t payload_capacity;
    veyra_value* payload;
} veyra_runtime_enum_object;

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static size_t
veyra_enum_object_compute_size_bytes(
    const veyra_runtime_enum_object* object) {
    if (object == NULL) {
        return sizeof(veyra_runtime_enum_object);
    }

    return sizeof(veyra_runtime_enum_object) +
           (object->payload_capacity * sizeof(veyra_value));
}

static void
veyra_enum_object_refresh_size(
    veyra_runtime_enum_object* object) {
    if (object == NULL) {
        return;
    }

    veyra_object_set_size_in_bytes(
        &object->base,
        veyra_enum_object_compute_size_bytes(object));
}

static int
veyra_enum_object_reserve_internal(
    veyra_runtime_enum_object* object,
    size_t new_capacity) {
    veyra_runtime_context* context = NULL;
    veyra_runtime_heap* heap = NULL;
    veyra_value* new_payload = NULL;
    size_t i = 0u;

    if (object == NULL) {
        return 0;
    }

    if (new_capacity <= object->payload_capacity) {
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

    new_payload = (veyra_value*)veyra_heap_realloc(
        heap,
        object->payload,
        object->payload_capacity * sizeof(veyra_value),
        new_capacity * sizeof(veyra_value),
        sizeof(void*));

    if (new_payload == NULL) {
        return 0;
    }

    for (i = object->payload_capacity; i < new_capacity; ++i) {
        new_payload[i] = veyra_value_make_void();
    }

    object->payload = new_payload;
    object->payload_capacity = new_capacity;
    veyra_enum_object_refresh_size(object);
    return 1;
}

static void
veyra_enum_object_clear_payload_references(
    veyra_runtime_enum_object* object) {
    size_t i = 0u;

    if (object == NULL || object->payload == NULL) {
        return;
    }

    for (i = 0; i < object->payload_size; ++i) {
        if (veyra_value_is_reference(&object->payload[i])) {
            veyra_value_clear(&object->payload[i]);
        }
    }
}

/* ========================================================================= */
/* Public-like runtime-local constructors                                    */
/* ========================================================================= */

extern "C" veyra_runtime_enum_object*
veyra_enum_object_create(
    veyra_runtime_context* context,
    uint32_t enum_type_id,
    uint32_t variant_tag,
    size_t payload_size) {
    veyra_runtime_heap* heap = NULL;
    veyra_runtime_enum_object* object = NULL;
    size_t i = 0u;

    if (context == NULL) {
        return NULL;
    }

    heap = veyra_runtime_get_heap(context);
    if (heap == NULL) {
        return NULL;
    }

    object = (veyra_runtime_enum_object*)veyra_heap_alloc(
        heap,
        sizeof(veyra_runtime_enum_object),
        sizeof(void*));

    if (object == NULL) {
        return NULL;
    }

    veyra_object_init(&object->base, VEYRA_OBJECT_KIND_ENUM);
    veyra_object_set_owner_context(&object->base, context);

    object->enum_type_id = enum_type_id;
    object->variant_tag = variant_tag;
    object->payload_size = payload_size;
    object->payload_capacity = payload_size;
    object->payload = NULL;

    if (payload_size != 0u) {
        object->payload = (veyra_value*)veyra_heap_alloc(
            heap,
            payload_size * sizeof(veyra_value),
            sizeof(void*));

        if (object->payload == NULL) {
            veyra_heap_free(
                heap,
                object,
                sizeof(veyra_runtime_enum_object),
                sizeof(void*));
            return NULL;
        }

        for (i = 0; i < payload_size; ++i) {
            object->payload[i] = veyra_value_make_void();
        }
    }

    veyra_enum_object_refresh_size(object);

    if (!veyra_heap_status_success(
            veyra_heap_register_object(
                heap,
                &object->base,
                veyra_object_get_size_in_bytes(&object->base)))) {
        if (object->payload != NULL) {
            veyra_heap_free(
                heap,
                object->payload,
                payload_size * sizeof(veyra_value),
                sizeof(void*));
        }
        veyra_heap_free(
            heap,
            object,
            sizeof(veyra_runtime_enum_object),
            sizeof(void*));
        return NULL;
    }

    return object;
}

extern "C" void
veyra_enum_object_destroy(
    veyra_runtime_enum_object* object) {
    veyra_runtime_context* context = NULL;
    veyra_runtime_heap* heap = NULL;

    if (object == NULL) {
        return;
    }

    context = veyra_object_get_owner_context(&object->base);
    heap = (context != NULL) ? veyra_runtime_get_heap(context) : NULL;

    veyra_enum_object_clear_payload_references(object);

    if (heap != NULL) {
        (void)veyra_heap_unregister_object(heap, &object->base);

        if (object->payload != NULL) {
            veyra_heap_free(
                heap,
                object->payload,
                object->payload_capacity * sizeof(veyra_value),
                sizeof(void*));
        }

        veyra_heap_free(
            heap,
            object,
            sizeof(veyra_runtime_enum_object),
            sizeof(void*));
    }
}

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

extern "C" uint32_t
veyra_enum_object_type_id(
    const veyra_runtime_enum_object* object) {
    return object != NULL ? object->enum_type_id : 0u;
}

extern "C" void
veyra_enum_object_set_type_id(
    veyra_runtime_enum_object* object,
    uint32_t enum_type_id) {
    if (object == NULL) {
        return;
    }

    object->enum_type_id = enum_type_id;
}

extern "C" uint32_t
veyra_enum_object_variant_tag(
    const veyra_runtime_enum_object* object) {
    return object != NULL ? object->variant_tag : 0u;
}

extern "C" void
veyra_enum_object_set_variant_tag(
    veyra_runtime_enum_object* object,
    uint32_t variant_tag) {
    if (object == NULL) {
        return;
    }

    object->variant_tag = variant_tag;
}

extern "C" size_t
veyra_enum_object_payload_size(
    const veyra_runtime_enum_object* object) {
    return object != NULL ? object->payload_size : 0u;
}

extern "C" size_t
veyra_enum_object_payload_capacity(
    const veyra_runtime_enum_object* object) {
    return object != NULL ? object->payload_capacity : 0u;
}

extern "C" int
veyra_enum_object_has_payload(
    const veyra_runtime_enum_object* object) {
    return object != NULL && object->payload_size != 0u;
}

extern "C" const veyra_value*
veyra_enum_object_payload_data(
    const veyra_runtime_enum_object* object) {
    return object != NULL ? object->payload : NULL;
}

extern "C" veyra_value*
veyra_enum_object_payload_data_mut(
    veyra_runtime_enum_object* object) {
    return object != NULL ? object->payload : NULL;
}

extern "C" const veyra_value*
veyra_enum_object_get_payload(
    const veyra_runtime_enum_object* object,
    size_t index) {
    if (object == NULL || index >= object->payload_size || object->payload == NULL) {
        return NULL;
    }

    return &object->payload[index];
}

extern "C" int
veyra_enum_object_set_payload(
    veyra_runtime_enum_object* object,
    size_t index,
    const veyra_value* value) {
    if (object == NULL || value == NULL) {
        return 0;
    }

    if (index >= object->payload_size || object->payload == NULL) {
        return 0;
    }

    object->payload[index] = *value;
    return 1;
}

/* ========================================================================= */
/* Capacity / mutation                                                       */
/* ========================================================================= */

extern "C" int
veyra_enum_object_reserve_payload(
    veyra_runtime_enum_object* object,
    size_t new_capacity) {
    return veyra_enum_object_reserve_internal(object, new_capacity);
}

extern "C" int
veyra_enum_object_resize_payload(
    veyra_runtime_enum_object* object,
    size_t new_size) {
    size_t i = 0u;

    if (object == NULL) {
        return 0;
    }

    if (new_size > object->payload_capacity) {
        size_t target_capacity = object->payload_capacity == 0u
            ? 4u
            : object->payload_capacity;

        while (target_capacity < new_size) {
            target_capacity *= 2u;
        }

        if (!veyra_enum_object_reserve_internal(object, target_capacity)) {
            return 0;
        }
    }

    if (new_size > object->payload_size && object->payload != NULL) {
        for (i = object->payload_size; i < new_size; ++i) {
            object->payload[i] = veyra_value_make_void();
        }
    } else if (new_size < object->payload_size && object->payload != NULL) {
        for (i = new_size; i < object->payload_size; ++i) {
            if (veyra_value_is_reference(&object->payload[i])) {
                veyra_value_clear(&object->payload[i]);
            }
            object->payload[i] = veyra_value_make_void();
        }
    }

    object->payload_size = new_size;
    return 1;
}

extern "C" void
veyra_enum_object_clear_payload(
    veyra_runtime_enum_object* object) {
    if (object == NULL) {
        return;
    }

    (void)veyra_enum_object_resize_payload(object, 0u);
}

/* ========================================================================= */
/* Value bridge helpers                                                      */
/* ========================================================================= */

extern "C" veyra_value
veyra_enum_object_as_value(
    veyra_runtime_enum_object* object) {
    if (object == NULL) {
        return veyra_value_make_null();
    }

    return veyra_value_make_object((veyra_runtime_object*)object);
}

extern "C" veyra_runtime_enum_object*
veyra_value_as_enum_object(
    const veyra_value* value) {
    veyra_runtime_object* object = NULL;

    if (value == NULL) {
        return NULL;
    }

    if (value->kind != VEYRA_VALUE_KIND_OBJECT_REF) {
        return NULL;
    }

    object = veyra_value_as_object(value);
    if (object == NULL || veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ENUM) {
        return NULL;
    }

    return (veyra_runtime_enum_object*)object;
}