/*
 * Veyra Runtime
 * extern_registry.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyra_runtime/extern_bridge.h"

#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Internal registry layout                                                  */
/* ========================================================================= */

struct veyra_extern_registry {
    veyra_extern_binding* entries;
    size_t count;
    size_t capacity;
};

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static int
veyra_extern_is_valid_string(const char* text) {
    return text != NULL && text[0] != '\0';
}

static int
veyra_extern_is_valid_kind(veyra_extern_kind kind) {
    switch (kind) {
        case VEYRA_EXTERN_KIND_NATIVE_FUNCTION:
        case VEYRA_EXTERN_KIND_HOST_SERVICE:
            return 1;
        default:
            return 0;
    }
}

static int
veyra_extern_binding_is_well_formed(const veyra_extern_binding* binding) {
    if (binding == NULL) {
        return 0;
    }

    if (!veyra_extern_is_valid_string(binding->module_name) ||
        !veyra_extern_is_valid_string(binding->symbol_name)) {
        return 0;
    }

    if (!veyra_extern_is_valid_kind(binding->kind)) {
        return 0;
    }

    if (binding->address_or_handle == 0u) {
        return 0;
    }

    return 1;
}

static int
veyra_extern_registry_ensure_capacity(
    veyra_extern_registry* registry,
    size_t min_capacity) {
    veyra_extern_binding* new_entries;
    size_t new_capacity;

    if (registry == NULL) {
        return 0;
    }

    if (registry->capacity >= min_capacity) {
        return 1;
    }

    new_capacity = (registry->capacity == 0u) ? 8u : registry->capacity;
    while (new_capacity < min_capacity) {
        if (new_capacity > ((size_t)-1) / 2u) {
            new_capacity = min_capacity;
            break;
        }
        new_capacity *= 2u;
    }

    new_entries = (veyra_extern_binding*)realloc(
        registry->entries,
        new_capacity * sizeof(veyra_extern_binding));

    if (new_entries == NULL) {
        return 0;
    }

    registry->entries = new_entries;
    registry->capacity = new_capacity;
    return 1;
}

static veyra_extern_binding*
veyra_extern_registry_find_mutable(
    veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name) {
    size_t i;

    if (registry == NULL ||
        !veyra_extern_is_valid_string(module_name) ||
        !veyra_extern_is_valid_string(symbol_name)) {
        return NULL;
    }

    for (i = 0u; i < registry->count; ++i) {
        if (strcmp(registry->entries[i].module_name, module_name) == 0 &&
            strcmp(registry->entries[i].symbol_name, symbol_name) == 0) {
            return &registry->entries[i];
        }
    }

    return NULL;
}

static veyra_extern_status
veyra_extern_call_native_function(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_extern_fn fn;

    if (binding == NULL || binding->address_or_handle == 0u) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    fn = (veyra_extern_fn)(uintptr_t)binding->address_or_handle;
    if (fn == NULL) {
        return VEYRA_EXTERN_STATUS_NOT_FOUND;
    }

    return fn(context, args, arg_count, out_result);
}

static veyra_extern_status
veyra_extern_validate_frame_against_binding(
    const veyra_extern_binding* binding,
    const veyra_abi_call_frame* frame) {
    (void)binding;

    if (frame == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (frame->call_kind == VEYRA_ABI_CALL_KIND_INVALID) {
        return VEYRA_EXTERN_STATUS_INVALID_CALL;
    }

    return VEYRA_EXTERN_STATUS_OK;
}

/* ========================================================================= */
/* Registry lifecycle                                                        */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_registry*
veyra_extern_registry_create(void) {
    veyra_extern_registry* registry;

    registry = (veyra_extern_registry*)calloc(1u, sizeof(veyra_extern_registry));
    if (registry == NULL) {
        return NULL;
    }

    registry->entries = NULL;
    registry->count = 0u;
    registry->capacity = 0u;
    return registry;
}

VEYRA_RUNTIME_API void
veyra_extern_registry_destroy(
    veyra_extern_registry* registry) {
    if (registry == NULL) {
        return;
    }

    if (registry->entries != NULL) {
        free(registry->entries);
        registry->entries = NULL;
    }

    registry->count = 0u;
    registry->capacity = 0u;
    free(registry);
}

VEYRA_RUNTIME_API void
veyra_extern_registry_clear(
    veyra_extern_registry* registry) {
    if (registry == NULL) {
        return;
    }

    registry->count = 0u;
}

/* ========================================================================= */
/* Registration                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_register(
    veyra_extern_registry* registry,
    const veyra_extern_binding* binding) {
    if (registry == NULL || binding == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (!veyra_extern_binding_is_well_formed(binding)) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (veyra_extern_registry_find_mutable(
            registry,
            binding->module_name,
            binding->symbol_name) != NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_CALL;
    }

    if (!veyra_extern_registry_ensure_capacity(registry, registry->count + 1u)) {
        return VEYRA_EXTERN_STATUS_CALL_FAILED;
    }

    registry->entries[registry->count] = *binding;
    registry->count += 1u;
    return VEYRA_EXTERN_STATUS_OK;
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_register_function(
    veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name,
    veyra_extern_fn fn,
    uint32_t type_id) {
    veyra_extern_binding binding;

    if (fn == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    binding.module_name = module_name;
    binding.symbol_name = symbol_name;
    binding.kind = VEYRA_EXTERN_KIND_HOST_SERVICE;
    binding.address_or_handle = (uint64_t)(uintptr_t)fn;
    binding.type_id = type_id;
    binding.flags = (uint32_t)(
        VEYRA_EXTERN_FLAG_REQUIRED |
        VEYRA_EXTERN_FLAG_RESOLVED);

    return veyra_extern_register(registry, &binding);
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_register_native_address(
    veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name,
    uint64_t address,
    uint32_t type_id) {
    veyra_extern_binding binding;

    binding.module_name = module_name;
    binding.symbol_name = symbol_name;
    binding.kind = VEYRA_EXTERN_KIND_NATIVE_FUNCTION;
    binding.address_or_handle = address;
    binding.type_id = type_id;
    binding.flags = (uint32_t)(
        VEYRA_EXTERN_FLAG_REQUIRED |
        VEYRA_EXTERN_FLAG_RESOLVED);

    return veyra_extern_register(registry, &binding);
}

/* ========================================================================= */
/* Lookup                                                                    */
/* ========================================================================= */

VEYRA_RUNTIME_API const veyra_extern_binding*
veyra_extern_find(
    const veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name) {
    size_t i;

    if (registry == NULL ||
        !veyra_extern_is_valid_string(module_name) ||
        !veyra_extern_is_valid_string(symbol_name)) {
        return NULL;
    }

    for (i = 0u; i < registry->count; ++i) {
        if (strcmp(registry->entries[i].module_name, module_name) == 0 &&
            strcmp(registry->entries[i].symbol_name, symbol_name) == 0) {
            return &registry->entries[i];
        }
    }

    return NULL;
}

VEYRA_RUNTIME_API int
veyra_extern_exists(
    const veyra_extern_registry* registry,
    const char* module_name,
    const char* symbol_name) {
    return veyra_extern_find(registry, module_name, symbol_name) != NULL;
}

/* ========================================================================= */
/* Invocation                                                                */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_call(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    if (binding == NULL || out_result == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (!veyra_extern_binding_is_well_formed(binding)) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if ((binding->flags & (uint32_t)VEYRA_EXTERN_FLAG_REQUIRED) != 0u &&
        (binding->flags & (uint32_t)VEYRA_EXTERN_FLAG_RESOLVED) == 0u) {
        return VEYRA_EXTERN_STATUS_NOT_FOUND;
    }

    switch (binding->kind) {
        case VEYRA_EXTERN_KIND_NATIVE_FUNCTION:
        case VEYRA_EXTERN_KIND_HOST_SERVICE:
            return veyra_extern_call_native_function(
                context,
                binding,
                args,
                arg_count,
                out_result);

        default:
            return VEYRA_EXTERN_STATUS_UNSUPPORTED;
    }
}

/* ========================================================================= */
/* ABI-based invocation                                                      */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_extern_status
veyra_extern_call_frame(
    veyra_runtime_context* context,
    const veyra_extern_binding* binding,
    const veyra_abi_call_frame* frame,
    veyra_value* out_result) {
    veyra_extern_status status;

    if (binding == NULL || frame == NULL || out_result == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    status = veyra_extern_validate_frame_against_binding(binding, frame);
    if (status != VEYRA_EXTERN_STATUS_OK) {
        return status;
    }

    return veyra_extern_call(
        context,
        binding,
        reinterpret_cast<const veyra_value*>(frame->arguments),
        frame->argument_count,
        out_result);
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

VEYRA_RUNTIME_API const char*
veyra_extern_status_string(
    veyra_extern_status status) {
    switch (status) {
        case VEYRA_EXTERN_STATUS_OK:
            return "ok";
        case VEYRA_EXTERN_STATUS_INVALID_ARGUMENT:
            return "invalid-argument";
        case VEYRA_EXTERN_STATUS_INVALID_CALL:
            return "invalid-call";
        case VEYRA_EXTERN_STATUS_TYPE_MISMATCH:
            return "type-mismatch";
        case VEYRA_EXTERN_STATUS_NOT_FOUND:
            return "not-found";
        case VEYRA_EXTERN_STATUS_CALL_FAILED:
            return "call-failed";
        case VEYRA_EXTERN_STATUS_ABI_ERROR:
            return "abi-error";
        case VEYRA_EXTERN_STATUS_UNSUPPORTED:
            return "unsupported";
        default:
            return "unknown";
    }
}

#ifdef __cplusplus
} /* extern "C" */
#endif