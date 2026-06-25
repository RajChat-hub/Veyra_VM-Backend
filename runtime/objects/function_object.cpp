/*
 * Veyra Runtime - Function Object Implementation
 */

#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/heap.h"
#include "veyra_runtime/runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Internal function object layout                                           */
/* ========================================================================= */

typedef struct veyra_runtime_function_object {
    veyra_runtime_object base;

    char* name;
    size_t name_length;

    uint32_t function_index;
    uint32_t module_id;
    uint32_t type_id;

    uint16_t arity;
    uint8_t is_native;

    uint64_t native_entry;

    size_t capture_count;
    size_t capture_capacity;
    veyra_value* captures;

} veyra_runtime_function_object;

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static size_t
veyra_function_object_compute_size(
    const veyra_runtime_function_object* obj) {
    if (obj == NULL) {
        return sizeof(veyra_runtime_function_object);
    }

    return sizeof(veyra_runtime_function_object) +
           obj->name_length +
           (obj->capture_capacity * sizeof(veyra_value));
}

static void
veyra_function_object_refresh_size(
    veyra_runtime_function_object* obj) {
    if (obj == NULL) return;

    veyra_object_set_size_in_bytes(
        &obj->base,
        veyra_function_object_compute_size(obj));
}

static void
veyra_function_object_clear_captures(
    veyra_runtime_function_object* obj) {
    size_t i;

    if (obj == NULL || obj->captures == NULL) return;

    for (i = 0; i < obj->capture_count; ++i) {
        if (veyra_value_is_reference(&obj->captures[i])) {
            veyra_value_clear(&obj->captures[i]);
        }
    }
}

/* ========================================================================= */
/* Creation / destruction                                                    */
/* ========================================================================= */

extern "C" veyra_runtime_function_object*
veyra_function_object_create(
    veyra_runtime_context* context,
    const char* name,
    size_t name_len) {

    veyra_runtime_heap* heap;
    veyra_runtime_function_object* obj;

    if (context == NULL) return NULL;

    heap = veyra_runtime_get_heap(context);
    if (heap == NULL) return NULL;

    obj = (veyra_runtime_function_object*)veyra_heap_alloc(
        heap,
        sizeof(veyra_runtime_function_object),
        sizeof(void*));

    if (obj == NULL) return NULL;

    memset(obj, 0, sizeof(*obj));

    veyra_object_init(&obj->base, VEYRA_OBJECT_KIND_FUNCTION);
    veyra_object_set_owner_context(&obj->base, context);

    if (name != NULL && name_len > 0) {
        obj->name = (char*)veyra_heap_alloc(
            heap,
            name_len + 1,
            1);

        if (obj->name == NULL) {
            veyra_heap_free(heap, obj, sizeof(*obj), sizeof(void*));
            return NULL;
        }

        memcpy(obj->name, name, name_len);
        obj->name[name_len] = '\0';
        obj->name_length = name_len;
    }

    veyra_function_object_refresh_size(obj);

    if (!veyra_heap_status_success(
            veyra_heap_register_object(
                heap,
                &obj->base,
                veyra_object_get_size_in_bytes(&obj->base)))) {

        if (obj->name) {
            veyra_heap_free(heap, obj->name, obj->name_length + 1, 1);
        }
        veyra_heap_free(heap, obj, sizeof(*obj), sizeof(void*));
        return NULL;
    }

    return obj;
}

extern "C" void
veyra_function_object_destroy(
    veyra_runtime_function_object* obj) {

    veyra_runtime_context* ctx;
    veyra_runtime_heap* heap;

    if (obj == NULL) return;

    ctx = veyra_object_get_owner_context(&obj->base);
    heap = ctx ? veyra_runtime_get_heap(ctx) : NULL;

    veyra_function_object_clear_captures(obj);

    if (heap) {
        veyra_heap_unregister_object(heap, &obj->base);

        if (obj->captures) {
            veyra_heap_free(
                heap,
                obj->captures,
                obj->capture_capacity * sizeof(veyra_value),
                sizeof(void*));
        }

        if (obj->name) {
            veyra_heap_free(
                heap,
                obj->name,
                obj->name_length + 1,
                1);
        }

        veyra_heap_free(
            heap,
            obj,
            sizeof(*obj),
            sizeof(void*));
    }
}

/* ========================================================================= */
/* Name                                                                      */
/* ========================================================================= */

extern "C" const char*
veyra_function_object_name(
    const veyra_runtime_function_object* obj) {
    return obj ? obj->name : NULL;
}

/* ========================================================================= */
/* Metadata                                                                  */
/* ========================================================================= */

extern "C" void
veyra_function_object_set_index(
    veyra_runtime_function_object* obj,
    uint32_t index) {
    if (obj) obj->function_index = index;
}

extern "C" uint32_t
veyra_function_object_index(
    const veyra_runtime_function_object* obj) {
    return obj ? obj->function_index : 0;
}

extern "C" void
veyra_function_object_set_native(
    veyra_runtime_function_object* obj,
    uint64_t entry) {
    if (obj) {
        obj->is_native = 1;
        obj->native_entry = entry;
    }
}

/* ========================================================================= */
/* Captures                                                                  */
/* ========================================================================= */

extern "C" int
veyra_function_object_add_capture(
    veyra_runtime_function_object* obj,
    const veyra_value* value) {

    size_t new_cap;
    veyra_runtime_heap* heap;
    veyra_value* new_buf;

    if (!obj || !value) return 0;

    if (obj->capture_count == obj->capture_capacity) {
        new_cap = obj->capture_capacity == 0 ? 4 : obj->capture_capacity * 2;

        heap = veyra_runtime_get_heap(
            veyra_object_get_owner_context(&obj->base));

        new_buf = (veyra_value*)veyra_heap_realloc(
            heap,
            obj->captures,
            obj->capture_capacity * sizeof(veyra_value),
            new_cap * sizeof(veyra_value),
            sizeof(void*));

        if (!new_buf) return 0;

        obj->captures = new_buf;
        obj->capture_capacity = new_cap;
    }

    obj->captures[obj->capture_count++] = *value;
    return 1;
}

/* ========================================================================= */
/* Value bridge                                                              */
/* ========================================================================= */

extern "C" veyra_value
veyra_function_object_as_value(
    veyra_runtime_function_object* obj) {

    if (!obj) return veyra_value_make_null();

    return veyra_value_make_object((veyra_runtime_object*)obj);
}