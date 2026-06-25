/*
 * Veyra Runtime
 * host_call.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyra_runtime/extern_bridge.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/abi.h"

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static veyra_extern_status
veyra_host_call_validate_string(const char* text) {
    return (text != NULL && text[0] != '\0')
        ? VEYRA_EXTERN_STATUS_OK
        : VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
}

static veyra_extern_status
veyra_host_call_validate_binding(
    const veyra_extern_binding* binding) {
    if (binding == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (veyra_host_call_validate_string(binding->module_name) !=
        VEYRA_EXTERN_STATUS_OK) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (veyra_host_call_validate_string(binding->symbol_name) !=
        VEYRA_EXTERN_STATUS_OK) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    switch (binding->kind) {
        case VEYRA_EXTERN_KIND_NATIVE_FUNCTION:
        case VEYRA_EXTERN_KIND_HOST_SERVICE:
            break;
        default:
            return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (binding->address_or_handle == 0u) {
        return VEYRA_EXTERN_STATUS_NOT_FOUND;
    }

    if ((binding->flags & (uint32_t)VEYRA_EXTERN_FLAG_REQUIRED) != 0u &&
        (binding->flags & (uint32_t)VEYRA_EXTERN_FLAG_RESOLVED) == 0u) {
        return VEYRA_EXTERN_STATUS_NOT_FOUND;
    }

    return VEYRA_EXTERN_STATUS_OK;
}

static veyra_extern_status
veyra_host_call_validate_result_pointer(
    veyra_value* out_result) {
    return out_result != NULL
        ? VEYRA_EXTERN_STATUS_OK
        : VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
}

static veyra_extern_status
veyra_host_call_validate_frame(
    const veyra_abi_call_frame* frame) {
    if (frame == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (frame->call_kind == VEYRA_ABI_CALL_KIND_INVALID) {
        return VEYRA_EXTERN_STATUS_INVALID_CALL;
    }

    if (frame->argument_count != 0u && frame->arguments == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    return VEYRA_EXTERN_STATUS_OK;
}

static void
veyra_host_call_zero_result(veyra_value* out_result) {
    if (out_result == NULL) {
        return;
    }

    memset(out_result, 0, sizeof(*out_result));
    out_result->kind = VEYRA_VALUE_KIND_INVALID;
}

static veyra_extern_status
veyra_host_call_dispatch_raw(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_extern_fn fn;

    (void)context;

    if (binding == NULL || out_result == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    fn = (veyra_extern_fn)(uintptr_t)binding->address_or_handle;
    if (fn == NULL) {
        return VEYRA_EXTERN_STATUS_NOT_FOUND;
    }

    return fn(context, args, arg_count, out_result);
}

static veyra_extern_status
veyra_host_call_validate_abi_type_id(
    const veyra_extern_binding* binding,
    const veyra_abi_call_frame* frame) {
    if (binding == NULL || frame == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (binding->type_id != 0u &&
        frame->type_id != 0u &&
        binding->type_id != frame->type_id) {
        return VEYRA_EXTERN_STATUS_TYPE_MISMATCH;
    }

    return VEYRA_EXTERN_STATUS_OK;
}

/* ========================================================================= */
/* Public host-call helpers                                                  */
/* ========================================================================= */

/*
 * These helpers intentionally live in this translation unit even though
 * the current public header is extern_bridge.h. They provide a dedicated
 * host/native dispatch layer that higher runtime or VM glue can call.
 */

VEYRA_RUNTIME_API veyra_extern_status
veyra_host_call(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_extern_status status;

    status = veyra_host_call_validate_binding(binding);
    if (status != VEYRA_EXTERN_STATUS_OK) {
        return status;
    }

    status = veyra_host_call_validate_result_pointer(out_result);
    if (status != VEYRA_EXTERN_STATUS_OK) {
        return status;
    }

    if (arg_count != 0u && args == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    veyra_host_call_zero_result(out_result);

    switch (binding->kind) {
        case VEYRA_EXTERN_KIND_NATIVE_FUNCTION:
        case VEYRA_EXTERN_KIND_HOST_SERVICE:
            return veyra_host_call_dispatch_raw(
                context,
                binding,
                args,
                arg_count,
                out_result);

        default:
            return VEYRA_EXTERN_STATUS_UNSUPPORTED;
    }
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_host_call_frame(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_abi_call_frame* frame,
    veyra_value* out_result) {
    veyra_extern_status status;

    status = veyra_host_call_validate_binding(binding);
    if (status != VEYRA_EXTERN_STATUS_OK) {
        return status;
    }

    status = veyra_host_call_validate_frame(frame);
    if (status != VEYRA_EXTERN_STATUS_OK) {
        return status;
    }

    status = veyra_host_call_validate_result_pointer(out_result);
    if (status != VEYRA_EXTERN_STATUS_OK) {
        return status;
    }

    status = veyra_host_call_validate_abi_type_id(binding, frame);
    if (status != VEYRA_EXTERN_STATUS_OK) {
        return status;
    }

    return veyra_host_call(
        context,
        binding,
        reinterpret_cast<const veyra_value*>(frame->arguments),
        frame->argument_count,
        out_result);
}

VEYRA_RUNTIME_API int
veyra_host_call_binding_matches(
    const veyra_extern_binding* binding,
    const char* module_name,
    const char* symbol_name) {
    if (binding == NULL ||
        module_name == NULL ||
        symbol_name == NULL ||
        binding->module_name == NULL ||
        binding->symbol_name == NULL) {
        return 0;
    }

    return strcmp(binding->module_name, module_name) == 0 &&
           strcmp(binding->symbol_name, symbol_name) == 0;
}

VEYRA_RUNTIME_API int
veyra_host_call_binding_is_callable(
    const veyra_extern_binding* binding) {
    if (binding == NULL) {
        return 0;
    }

    if (veyra_host_call_validate_binding(binding) != VEYRA_EXTERN_STATUS_OK) {
        return 0;
    }

    return 1;
}

#ifdef __cplusplus
} /* extern "C" */
#endif