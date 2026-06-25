#ifndef VEYRA_RUNTIME_OBJECT_H
#define VEYRA_RUNTIME_OBJECT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/api.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Forward declarations                                                      */
/* ========================================================================= */

typedef struct veyra_runtime_context veyra_runtime_context;
typedef struct veyra_runtime_object veyra_runtime_object;

/* ========================================================================= */
/* Object kind                                                               */
/* ========================================================================= */

typedef enum veyra_object_kind {
    VEYRA_OBJECT_KIND_INVALID = 0,
    VEYRA_OBJECT_KIND_STRING,
    VEYRA_OBJECT_KIND_ARRAY,
    VEYRA_OBJECT_KIND_ENUM,
    VEYRA_OBJECT_KIND_FUNCTION,
    VEYRA_OBJECT_KIND_TYPE
} veyra_object_kind;

/* ========================================================================= */
/* Object flags                                                              */
/* ========================================================================= */

typedef enum veyra_object_flag {
    VEYRA_OBJECT_FLAG_NONE         = 0,
    VEYRA_OBJECT_FLAG_MANAGED      = 1u << 0u,
    VEYRA_OBJECT_FLAG_MARKED       = 1u << 1u,
    VEYRA_OBJECT_FLAG_IMMUTABLE    = 1u << 2u,
    VEYRA_OBJECT_FLAG_HAS_FINALIZER= 1u << 3u,
    VEYRA_OBJECT_FLAG_RUNTIME_OWNED= 1u << 4u
} veyra_object_flag;

/* ========================================================================= */
/* Base object layout                                                        */
/* ========================================================================= */

struct veyra_runtime_object {
    veyra_object_kind kind;
    uint32_t flags;
    uint32_t type_id;
    size_t size_in_bytes;
    struct veyra_runtime_object* gc_next;
    veyra_runtime_context* owner_context;
};

/* ========================================================================= */
/* Object lifecycle / initialization                                         */
/* ========================================================================= */

VEYRA_RUNTIME_API void
veyra_object_init(
    veyra_runtime_object* object,
    veyra_object_kind kind);

VEYRA_RUNTIME_API void
veyra_object_reset(
    veyra_runtime_object* object);

/* ========================================================================= */
/* Object metadata                                                           */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_object_kind
veyra_object_get_kind(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_set_kind(
    veyra_runtime_object* object,
    veyra_object_kind kind);

VEYRA_RUNTIME_API uint32_t
veyra_object_get_flags(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_set_flags(
    veyra_runtime_object* object,
    uint32_t flags);

VEYRA_RUNTIME_API int
veyra_object_has_flag(
    const veyra_runtime_object* object,
    veyra_object_flag flag);

VEYRA_RUNTIME_API void
veyra_object_add_flag(
    veyra_runtime_object* object,
    veyra_object_flag flag);

VEYRA_RUNTIME_API void
veyra_object_clear_flag(
    veyra_runtime_object* object,
    veyra_object_flag flag);

VEYRA_RUNTIME_API uint32_t
veyra_object_get_type_id(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_set_type_id(
    veyra_runtime_object* object,
    uint32_t type_id);

VEYRA_RUNTIME_API size_t
veyra_object_get_size_in_bytes(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_set_size_in_bytes(
    veyra_runtime_object* object,
    size_t size_in_bytes);

/* ========================================================================= */
/* GC linkage                                                                */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_runtime_object*
veyra_object_get_gc_next(
    veyra_runtime_object* object);

VEYRA_RUNTIME_API const veyra_runtime_object*
veyra_object_get_gc_next_const(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_set_gc_next(
    veyra_runtime_object* object,
    veyra_runtime_object* next);

/* ========================================================================= */
/* Owner context                                                             */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_runtime_context*
veyra_object_get_owner_context(
    veyra_runtime_object* object);

VEYRA_RUNTIME_API const veyra_runtime_context*
veyra_object_get_owner_context_const(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_set_owner_context(
    veyra_runtime_object* object,
    veyra_runtime_context* context);

/* ========================================================================= */
/* State helpers                                                             */
/* ========================================================================= */

VEYRA_RUNTIME_API int
veyra_object_is_valid(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API int
veyra_object_is_managed(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API int
veyra_object_is_marked(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API int
veyra_object_is_immutable(
    const veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_mark(
    veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_object_unmark(
    veyra_runtime_object* object);

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API const char*
veyra_object_kind_string(
    veyra_object_kind kind);

/* ========================================================================= */
/* Inline helpers                                                            */
/* ========================================================================= */

static inline int
veyra_object_flag_is_set(uint32_t flags, veyra_object_flag flag) {
    return (flags & (uint32_t)flag) != 0u;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_OBJECT_H */
