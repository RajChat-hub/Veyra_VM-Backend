/*
 * Veyra Runtime - Base Object Implementation
 */

#include "veyra_runtime/object.h"

#include <string.h>

/* ========================================================================= */
/* Object lifecycle / initialization                                         */
/* ========================================================================= */

void
veyra_object_init(
    veyra_runtime_object* object,
    veyra_object_kind kind) {
    if (object == NULL) {
        return;
    }

    object->kind = kind;
    object->flags = (uint32_t)VEYRA_OBJECT_FLAG_NONE;
    object->type_id = 0u;
    object->size_in_bytes = sizeof(veyra_runtime_object);
    object->gc_next = NULL;
    object->owner_context = NULL;
}

void
veyra_object_reset(
    veyra_runtime_object* object) {
    if (object == NULL) {
        return;
    }

    memset(object, 0, sizeof(*object));
    object->kind = VEYRA_OBJECT_KIND_INVALID;
    object->size_in_bytes = sizeof(veyra_runtime_object);
}

/* ========================================================================= */
/* Object metadata                                                           */
/* ========================================================================= */

veyra_object_kind
veyra_object_get_kind(
    const veyra_runtime_object* object) {
    return object != NULL ? object->kind : VEYRA_OBJECT_KIND_INVALID;
}

void
veyra_object_set_kind(
    veyra_runtime_object* object,
    veyra_object_kind kind) {
    if (object == NULL) {
        return;
    }

    object->kind = kind;
}

uint32_t
veyra_object_get_flags(
    const veyra_runtime_object* object) {
    return object != NULL ? object->flags : 0u;
}

void
veyra_object_set_flags(
    veyra_runtime_object* object,
    uint32_t flags) {
    if (object == NULL) {
        return;
    }

    object->flags = flags;
}

int
veyra_object_has_flag(
    const veyra_runtime_object* object,
    veyra_object_flag flag) {
    if (object == NULL) {
        return 0;
    }

    return veyra_object_flag_is_set(object->flags, flag);
}

void
veyra_object_add_flag(
    veyra_runtime_object* object,
    veyra_object_flag flag) {
    if (object == NULL) {
        return;
    }

    object->flags |= (uint32_t)flag;
}

void
veyra_object_clear_flag(
    veyra_runtime_object* object,
    veyra_object_flag flag) {
    if (object == NULL) {
        return;
    }

    object->flags &= ~((uint32_t)flag);
}

uint32_t
veyra_object_get_type_id(
    const veyra_runtime_object* object) {
    return object != NULL ? object->type_id : 0u;
}

void
veyra_object_set_type_id(
    veyra_runtime_object* object,
    uint32_t type_id) {
    if (object == NULL) {
        return;
    }

    object->type_id = type_id;
}

size_t
veyra_object_get_size_in_bytes(
    const veyra_runtime_object* object) {
    return object != NULL ? object->size_in_bytes : 0u;
}

void
veyra_object_set_size_in_bytes(
    veyra_runtime_object* object,
    size_t size_in_bytes) {
    if (object == NULL) {
        return;
    }

    object->size_in_bytes = size_in_bytes;
}

/* ========================================================================= */
/* GC linkage                                                                */
/* ========================================================================= */

veyra_runtime_object*
veyra_object_get_gc_next(
    veyra_runtime_object* object) {
    return object != NULL ? object->gc_next : NULL;
}

const veyra_runtime_object*
veyra_object_get_gc_next_const(
    const veyra_runtime_object* object) {
    return object != NULL ? object->gc_next : NULL;
}

void
veyra_object_set_gc_next(
    veyra_runtime_object* object,
    veyra_runtime_object* next) {
    if (object == NULL) {
        return;
    }

    object->gc_next = next;
}

/* ========================================================================= */
/* Owner context                                                             */
/* ========================================================================= */

veyra_runtime_context*
veyra_object_get_owner_context(
    veyra_runtime_object* object) {
    return object != NULL ? object->owner_context : NULL;
}

const veyra_runtime_context*
veyra_object_get_owner_context_const(
    const veyra_runtime_object* object) {
    return object != NULL ? object->owner_context : NULL;
}

void
veyra_object_set_owner_context(
    veyra_runtime_object* object,
    veyra_runtime_context* context) {
    if (object == NULL) {
        return;
    }

    object->owner_context = context;
}

/* ========================================================================= */
/* State helpers                                                             */
/* ========================================================================= */

int
veyra_object_is_valid(
    const veyra_runtime_object* object) {
    return object != NULL &&
           object->kind != VEYRA_OBJECT_KIND_INVALID;
}

int
veyra_object_is_managed(
    const veyra_runtime_object* object) {
    return veyra_object_has_flag(object, VEYRA_OBJECT_FLAG_MANAGED);
}

int
veyra_object_is_marked(
    const veyra_runtime_object* object) {
    return veyra_object_has_flag(object, VEYRA_OBJECT_FLAG_MARKED);
}

int
veyra_object_is_immutable(
    const veyra_runtime_object* object) {
    return veyra_object_has_flag(object, VEYRA_OBJECT_FLAG_IMMUTABLE);
}

void
veyra_object_mark(
    veyra_runtime_object* object) {
    if (object == NULL) {
        return;
    }

    veyra_object_add_flag(object, VEYRA_OBJECT_FLAG_MARKED);
}

void
veyra_object_unmark(
    veyra_runtime_object* object) {
    if (object == NULL) {
        return;
    }

    veyra_object_clear_flag(object, VEYRA_OBJECT_FLAG_MARKED);
}

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

const char*
veyra_object_kind_string(
    veyra_object_kind kind) {
    switch (kind) {
        case VEYRA_OBJECT_KIND_INVALID:
            return "invalid";
        case VEYRA_OBJECT_KIND_STRING:
            return "string";
        case VEYRA_OBJECT_KIND_ARRAY:
            return "array";
        case VEYRA_OBJECT_KIND_ENUM:
            return "enum";
        case VEYRA_OBJECT_KIND_FUNCTION:
            return "function";
        case VEYRA_OBJECT_KIND_TYPE:
            return "type";
        default:
            return "unknown";
    }
}