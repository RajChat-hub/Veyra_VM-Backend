/*
 * Veyra Runtime - Type Object Implementation
 */

#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/heap.h"
#include "veyra_runtime/runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Type object layout                                                        */
/* ========================================================================= */

typedef struct veyra_runtime_type_object {
    veyra_runtime_object base;

    char* name;
    size_t name_length;

    uint32_t type_id;
    uint32_t size;
    uint32_t alignment;

    uint8_t is_reference;
    uint8_t is_nullable;

} veyra_runtime_type_object;

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static size_t
veyra_type_object_compute_size(
    const veyra_runtime_type_object* obj) {

    if (!obj) return sizeof(veyra_runtime_type_object);

    return sizeof(veyra_runtime_type_object) +
           obj->name_length;
}

static void
veyra_type_object_refresh_size(
    veyra_runtime_type_object* obj) {

    if (!obj) return;

    veyra_object_set_size_in_bytes(
        &obj->base,
        veyra_type_object_compute_size(obj));
}

/* ========================================================================= */
/* Creation                                                                  */
/* ========================================================================= */

extern "C" veyra_runtime_type_object*
veyra_type_object_create(
    veyra_runtime_context* context,
    const char* name,
    size_t name_len) {

    veyra_runtime_heap* heap;
    veyra_runtime_type_object* obj;

    if (!context) return NULL;

    heap = veyra_runtime_get_heap(context);
    if (!heap) return NULL;

    obj = (veyra_runtime_type_object*)veyra_heap_alloc(
        heap,
        sizeof(veyra_runtime_type_object),
        sizeof(void*));

    if (!obj) return NULL;

    memset(obj, 0, sizeof(*obj));

    veyra_object_init(&obj->base, VEYRA_OBJECT_KIND_TYPE);
    veyra_object_set_owner_context(&obj->base, context);

    if (name && name_len > 0) {
        obj->name = (char*)veyra_heap_alloc(
            heap,
            name_len + 1,
            1);

        if (!obj->name) {
            veyra_heap_free(heap, obj, sizeof(*obj), sizeof(void*));
            return NULL;
        }

        memcpy(obj->name, name, name_len);
        obj->name[name_len] = '\0';
        obj->name_length = name_len;
    }

    veyra_type_object_refresh_size(obj);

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

/* ========================================================================= */
/* Destruction                                                               */
/* ========================================================================= */

extern "C" void
veyra_type_object_destroy(
    veyra_runtime_type_object* obj) {

    veyra_runtime_context* ctx;
    veyra_runtime_heap* heap;

    if (!obj) return;

    ctx = veyra_object_get_owner_context(&obj->base);
    heap = ctx ? veyra_runtime_get_heap(ctx) : NULL;

    if (heap) {
        veyra_heap_unregister_object(heap, &obj->base);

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
/* Metadata                                                                  */
/* ========================================================================= */

extern "C" void
veyra_type_object_set_type_id(
    veyra_runtime_type_object* obj,
    uint32_t type_id) {
    if (obj) obj->type_id = type_id;
}

extern "C" uint32_t
veyra_type_object_get_type_id(
    const veyra_runtime_type_object* obj) {
    return obj ? obj->type_id : 0;
}

extern "C" void
veyra_type_object_set_size(
    veyra_runtime_type_object* obj,
    uint32_t size) {
    if (obj) obj->size = size;
}

extern "C" uint32_t
veyra_type_object_get_size(
    const veyra_runtime_type_object* obj) {
    return obj ? obj->size : 0;
}

extern "C" void
veyra_type_object_set_alignment(
    veyra_runtime_type_object* obj,
    uint32_t alignment) {
    if (obj) obj->alignment = alignment;
}

extern "C" uint32_t
veyra_type_object_get_alignment(
    const veyra_runtime_type_object* obj) {
    return obj ? obj->alignment : 0;
}

extern "C" void
veyra_type_object_set_reference(
    veyra_runtime_type_object* obj,
    int is_ref) {
    if (obj) obj->is_reference = is_ref ? 1 : 0;
}

extern "C" int
veyra_type_object_is_reference(
    const veyra_runtime_type_object* obj) {
    return obj ? obj->is_reference : 0;
}

extern "C" void
veyra_type_object_set_nullable(
    veyra_runtime_type_object* obj,
    int is_nullable) {
    if (obj) obj->is_nullable = is_nullable ? 1 : 0;
}

extern "C" int
veyra_type_object_is_nullable(
    const veyra_runtime_type_object* obj) {
    return obj ? obj->is_nullable : 0;
}

/* ========================================================================= */
/* Name                                                                      */
/* ========================================================================= */

extern "C" const char*
veyra_type_object_name(
    const veyra_runtime_type_object* obj) {
    return obj ? obj->name : NULL;
}

/* ========================================================================= */
/* Value bridge                                                              */
/* ========================================================================= */

extern "C" veyra_value
veyra_type_object_as_value(
    veyra_runtime_type_object* obj) {

    if (!obj) return veyra_value_make_null();

    return veyra_value_make_object((veyra_runtime_object*)obj);
}