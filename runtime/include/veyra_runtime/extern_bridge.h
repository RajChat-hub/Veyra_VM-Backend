#ifndef VEYRA_RUNTIME_EXTERN_BRIDGE_H
#define VEYRA_RUNTIME_EXTERN_BRIDGE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/api.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/abi.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Forward declarations                                                      */
/* ========================================================================= */

typedef struct veyra_runtime_context veyra_runtime_context;

/* ========================================================================= */
/* Extern call kind                                                          */
/* ========================================================================= */

typedef enum veyra_extern_kind {
    VEYRA_EXTERN_KIND_INVALID = 0,
    VEYRA_EXTERN_KIND_NATIVE_FUNCTION,
    VEYRA_EXTERN_KIND_HOST_SERVICE
} veyra_extern_kind;

/* ========================================================================= */
/* Extern status                                                             */
/* ========================================================================= */

typedef enum veyra_extern_status {
    VEYRA_EXTERN_STATUS_OK = 0,
    VEYRA_EXTERN_STATUS_INVALID_ARGUMENT,
    VEYRA_EXTERN_STATUS_INVALID_CALL,
    VEYRA_EXTERN_STATUS_TYPE_MISMATCH,
    VEYRA_EXTERN_STATUS_NOT_FOUND,
    VEYRA_EXTERN_STATUS_CALL_FAILED,
    VEYRA_EXTERN_STATUS_ABI_ERROR,
    VEYRA_EXTERN_STATUS_UNSUPPORTED
} veyra_extern_status;

/* ========================================================================= */
/* Extern function signature                                                 */
/* ========================================================================= */

typedef veyra_extern_status (*veyra_extern_fn)(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result);

/* ========================================================================= */
/* Extern binding entry                                                      */
/* ========================================================================= */

typedef struct veyra_extern_binding {
    const char* module_name;
    const char* symbol_name;

    veyra_extern_kind kind;

    uint64_t address_or_handle;
    uint32_t type_id;

    uint32_t flags;
} veyra_extern_binding;

/* ========================================================================= */
/* Extern flags                                                              */
/* ========================================================================= */

typedef enum veyra_extern_flag {
    VEYRA_EXTERN_FLAG_NONE       = 0,
    VEYRA_EXTERN_FLAG_REQUIRED   = 1u << 0u,
    VEYRA_EXTERN_FLAG_RESOLVED   = 1u << 1u,
    VEYRA_EXTERN_FLAG_LAZY       = 1u << 2u
} veyra_extern_flag;

/* ========================================================================= */
/* Extern registry                                                           */
/* ========================================================================= */

typedef struct veyra_extern_registry veyra_extern_registry;

/* ========================================================================= */
/* Registry lifecycle                                                        */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_registry*
veyra_extern_registry_create(void);

VEYRA_RUNTIME_API void
veyra_extern_registry_destroy(
    veyra_extern_registry* registry);

VEYRA_RUNTIME_API void
veyra_extern_registry_clear(
    veyra_extern_registry* registry);

/* ========================================================================= */
/* Registration                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_register(
    veyra_extern_registry* registry,
    const veyra_extern_binding* binding);

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_register_function(
    veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name,
    veyra_extern_fn fn,
    uint32_t type_id);

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_register_native_address(
    veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name,
    uint64_t address,
    uint32_t type_id);

/* ========================================================================= */
/* Lookup                                                                    */
/* ========================================================================= */

VEYRA_RUNTIME_API const veyra_extern_binding*
veyra_extern_find(
    const veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name);

VEYRA_RUNTIME_API int
veyra_extern_exists(
    const veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name);

/* ========================================================================= */
/* Invocation                                                                */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_call(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result);

/* ========================================================================= */
/* ABI-based invocation                                                      */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_call_frame(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_abi_call_frame* frame,
    veyra_value* out_result);

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

VEYRA_RUNTIME_API const char*
veyra_extern_status_string(
    veyra_extern_status status);

static inline int
veyra_extern_status_success(veyra_extern_status status) {
    return status == VEYRA_EXTERN_STATUS_OK;
}

static inline int
veyra_extern_flag_is_set(uint32_t flags, veyra_extern_flag flag) {
    return (flags & (uint32_t)flag) != 0u;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_EXTERN_BRIDGE_H */
