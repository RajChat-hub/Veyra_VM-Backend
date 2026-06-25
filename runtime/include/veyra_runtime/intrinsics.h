#ifndef VEYRA_RUNTIME_INTRINSICS_H
#define VEYRA_RUNTIME_INTRINSICS_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/api.h"
#include "veyra_runtime/value.h"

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
/* Intrinsic status                                                          */
/* ========================================================================= */

typedef enum veyra_intrinsic_status {
    VEYRA_INTRINSIC_STATUS_OK = 0,
    VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT,
    VEYRA_INTRINSIC_STATUS_INVALID_STATE,
    VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH,
    VEYRA_INTRINSIC_STATUS_OUT_OF_BOUNDS,
    VEYRA_INTRINSIC_STATUS_DIVIDE_BY_ZERO,
    VEYRA_INTRINSIC_STATUS_PANIC,
    VEYRA_INTRINSIC_STATUS_UNSUPPORTED
} veyra_intrinsic_status;

/* ========================================================================= */
/* Intrinsic identifiers                                                     */
/* ========================================================================= */

typedef enum veyra_intrinsic_id {
    VEYRA_INTRINSIC_INVALID = 0,

    VEYRA_INTRINSIC_PANIC,
    VEYRA_INTRINSIC_ABORT,

    VEYRA_INTRINSIC_PRINT,
    VEYRA_INTRINSIC_PRINTLN,

    VEYRA_INTRINSIC_STRING_LENGTH,
    VEYRA_INTRINSIC_STRING_CONCAT,

    VEYRA_INTRINSIC_ARRAY_LENGTH,
    VEYRA_INTRINSIC_ARRAY_GET,
    VEYRA_INTRINSIC_ARRAY_SET,
    VEYRA_INTRINSIC_ARRAY_PUSH,

    VEYRA_INTRINSIC_REF_EQ,
    VEYRA_INTRINSIC_VALUE_EQ,

    VEYRA_INTRINSIC_I32_ADD,
    VEYRA_INTRINSIC_I32_SUB,
    VEYRA_INTRINSIC_I32_MUL,
    VEYRA_INTRINSIC_I32_DIV,

    VEYRA_INTRINSIC_I64_ADD,
    VEYRA_INTRINSIC_I64_SUB,
    VEYRA_INTRINSIC_I64_MUL,
    VEYRA_INTRINSIC_I64_DIV,

    VEYRA_INTRINSIC_F32_ADD,
    VEYRA_INTRINSIC_F32_SUB,
    VEYRA_INTRINSIC_F32_MUL,
    VEYRA_INTRINSIC_F32_DIV,

    VEYRA_INTRINSIC_F64_ADD,
    VEYRA_INTRINSIC_F64_SUB,
    VEYRA_INTRINSIC_F64_MUL,
    VEYRA_INTRINSIC_F64_DIV
} veyra_intrinsic_id;

/* ========================================================================= */
/* Intrinsic function signature                                              */
/* ========================================================================= */

typedef veyra_intrinsic_status (*veyra_intrinsic_fn)(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result);

/* ========================================================================= */
/* Intrinsic descriptor                                                      */
/* ========================================================================= */

typedef struct veyra_intrinsic_info {
    veyra_intrinsic_id id;
    const char* name;
    uint32_t min_arity;
    uint32_t max_arity;
    uint32_t flags;
} veyra_intrinsic_info;

/* ========================================================================= */
/* Intrinsic flags                                                           */
/* ========================================================================= */

typedef enum veyra_intrinsic_flag {
    VEYRA_INTRINSIC_FLAG_NONE          = 0,
    VEYRA_INTRINSIC_FLAG_PURE          = 1u << 0u,
    VEYRA_INTRINSIC_FLAG_NO_PANIC      = 1u << 1u,
    VEYRA_INTRINSIC_FLAG_RUNTIME_BOUND = 1u << 2u,
    VEYRA_INTRINSIC_FLAG_VARIADIC      = 1u << 3u
} veyra_intrinsic_flag;

/* ========================================================================= */
/* Query / lookup                                                            */
/* ========================================================================= */

VEYRA_RUNTIME_API const veyra_intrinsic_info*
veyra_intrinsic_get_info(
    veyra_intrinsic_id id);

VEYRA_RUNTIME_API veyra_intrinsic_id
veyra_intrinsic_parse(
    const char* name);

VEYRA_RUNTIME_API const char*
veyra_intrinsic_name(
    veyra_intrinsic_id id);

VEYRA_RUNTIME_API int
veyra_intrinsic_is_valid(
    veyra_intrinsic_id id);

/* ========================================================================= */
/* Dispatch                                                                  */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_intrinsic_status
veyra_intrinsic_call(
    veyra_runtime_context* context,
    veyra_intrinsic_id id,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result);

VEYRA_RUNTIME_API veyra_intrinsic_fn
veyra_intrinsic_get_function(
    veyra_intrinsic_id id);

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API const char*
veyra_intrinsic_status_string(
    veyra_intrinsic_status status);

/* ========================================================================= */
/* Inline helpers                                                            */
/* ========================================================================= */

static inline int
veyra_intrinsic_flag_is_set(uint32_t flags, veyra_intrinsic_flag flag) {
    return (flags & (uint32_t)flag) != 0u;
}

static inline int
veyra_intrinsic_status_success(veyra_intrinsic_status status) {
    return status == VEYRA_INTRINSIC_STATUS_OK;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_INTRINSICS_H */
