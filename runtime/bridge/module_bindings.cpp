/*
 * Veyra Runtime
 * module_bindings.cpp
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
/* Internal module-binding structures                                        */
/* ========================================================================= */

typedef struct veyra_module_binding_entry {
    char* module_name;
    veyra_extern_registry* registry;
    uint32_t flags;
} veyra_module_binding_entry;

typedef struct veyra_module_binding_table {
    veyra_module_binding_entry* entries;
    size_t count;
    size_t capacity;
} veyra_module_binding_table;

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static size_t
veyra_module_bindings_invalid_index(void) {
    return (size_t)-1;
}

static int
veyra_module_bindings_is_valid_string(const char* text) {
    return text != NULL && text[0] != '\0';
}

static char*
veyra_module_bindings_strdup(const char* text) {
    size_t len;
    char* copy;

    if (text == NULL) {
        return NULL;
    }

    len = strlen(text);
    copy = (char*)malloc(len + 1u);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, text, len + 1u);
    return copy;
}

static void
veyra_module_bindings_entry_reset(
    veyra_module_binding_entry* entry) {
    if (entry == NULL) {
        return;
    }

    if (entry->module_name != NULL) {
        free(entry->module_name);
        entry->module_name = NULL;
    }

    if (entry->registry != NULL) {
        veyra_extern_registry_destroy(entry->registry);
        entry->registry = NULL;
    }

    entry->flags = 0u;
}

static int
veyra_module_bindings_ensure_capacity(
    veyra_module_binding_table* table,
    size_t min_capacity) {
    veyra_module_binding_entry* new_entries;
    size_t new_capacity;
    size_t i;

    if (table == NULL) {
        return 0;
    }

    if (table->capacity >= min_capacity) {
        return 1;
    }

    new_capacity = (table->capacity == 0u) ? 8u : table->capacity;
    while (new_capacity < min_capacity) {
        if (new_capacity > ((size_t)-1) / 2u) {
            new_capacity = min_capacity;
            break;
        }
        new_capacity *= 2u;
    }

    new_entries = (veyra_module_binding_entry*)malloc(
        new_capacity * sizeof(veyra_module_binding_entry));
    if (new_entries == NULL) {
        return 0;
    }

    for (i = 0u; i < new_capacity; ++i) {
        new_entries[i].module_name = NULL;
        new_entries[i].registry = NULL;
        new_entries[i].flags = 0u;
    }

    for (i = 0u; i < table->count; ++i) {
        new_entries[i] = table->entries[i];
        table->entries[i].module_name = NULL;
        table->entries[i].registry = NULL;
        table->entries[i].flags = 0u;
    }

    if (table->entries != NULL) {
        free(table->entries);
    }

    table->entries = new_entries;
    table->capacity = new_capacity;
    return 1;
}

static size_t
veyra_module_bindings_find_index(
    const veyra_module_binding_table* table,
    const char* module_name) {
    size_t i;

    if (table == NULL || !veyra_module_bindings_is_valid_string(module_name)) {
        return veyra_module_bindings_invalid_index();
    }

    for (i = 0u; i < table->count; ++i) {
        if (table->entries[i].module_name != NULL &&
            strcmp(table->entries[i].module_name, module_name) == 0) {
            return i;
        }
    }

    return veyra_module_bindings_invalid_index();
}

static veyra_module_binding_entry*
veyra_module_bindings_find_entry_mutable(
    veyra_module_binding_table* table,
    const char* module_name) {
    size_t index;

    index = veyra_module_bindings_find_index(table, module_name);
    if (index == veyra_module_bindings_invalid_index()) {
        return NULL;
    }

    return &table->entries[index];
}

static const veyra_module_binding_entry*
veyra_module_bindings_find_entry(
    const veyra_module_binding_table* table,
    const char* module_name) {
    size_t index;

    index = veyra_module_bindings_find_index(table, module_name);
    if (index == veyra_module_bindings_invalid_index()) {
        return NULL;
    }

    return &table->entries[index];
}

static veyra_extern_status
veyra_module_bindings_register_module_in_table(
    veyra_module_binding_table* table,
    const char* module_name,
    uint32_t flags) {
    veyra_module_binding_entry* entry;
    char* module_copy;
    veyra_extern_registry* registry;

    if (table == NULL || !veyra_module_bindings_is_valid_string(module_name)) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (veyra_module_bindings_find_entry(table, module_name) != NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_CALL;
    }

    if (!veyra_module_bindings_ensure_capacity(table, table->count + 1u)) {
        return VEYRA_EXTERN_STATUS_CALL_FAILED;
    }

    module_copy = veyra_module_bindings_strdup(module_name);
    if (module_copy == NULL) {
        return VEYRA_EXTERN_STATUS_CALL_FAILED;
    }

    registry = veyra_extern_registry_create();
    if (registry == NULL) {
        free(module_copy);
        return VEYRA_EXTERN_STATUS_CALL_FAILED;
    }

    entry = &table->entries[table->count];
    entry->module_name = module_copy;
    entry->registry = registry;
    entry->flags = flags;

    table->count += 1u;
    return VEYRA_EXTERN_STATUS_OK;
}

static veyra_extern_status
veyra_module_bindings_unregister_module_in_table(
    veyra_module_binding_table* table,
    const char* module_name) {
    size_t index;
    size_t i;

    if (table == NULL || !veyra_module_bindings_is_valid_string(module_name)) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    index = veyra_module_bindings_find_index(table, module_name);
    if (index == veyra_module_bindings_invalid_index()) {
        return VEYRA_EXTERN_STATUS_NOT_FOUND;
    }

    veyra_module_bindings_entry_reset(&table->entries[index]);

    for (i = index; i + 1u < table->count; ++i) {
        table->entries[i] = table->entries[i + 1u];
        table->entries[i + 1u].module_name = NULL;
        table->entries[i + 1u].registry = NULL;
        table->entries[i + 1u].flags = 0u;
    }

    table->count -= 1u;
    return VEYRA_EXTERN_STATUS_OK;
}

static void
veyra_module_bindings_clear(
    veyra_module_binding_table* table) {
    size_t i;

    if (table == NULL) {
        return;
    }

    for (i = 0u; i < table->count; ++i) {
        veyra_module_bindings_entry_reset(&table->entries[i]);
    }

    table->count = 0u;
}

static veyra_extern_status
veyra_module_bindings_register_binding(
    veyra_module_binding_table* table,
    const veyra_extern_binding* binding) {
    veyra_module_binding_entry* entry;
    veyra_extern_status status;

    if (table == NULL || binding == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    if (!veyra_module_bindings_is_valid_string(binding->module_name)) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    entry = veyra_module_bindings_find_entry_mutable(table, binding->module_name);
    if (entry == NULL) {
        status = veyra_module_bindings_register_module_in_table(table, binding->module_name, 0u);
        if (status != VEYRA_EXTERN_STATUS_OK) {
            return status;
        }

        entry = veyra_module_bindings_find_entry_mutable(table, binding->module_name);
        if (entry == NULL) {
            return VEYRA_EXTERN_STATUS_CALL_FAILED;
        }
    }

    return veyra_extern_register(entry->registry, binding);
}

static const veyra_extern_binding*
veyra_module_bindings_find_binding(
    const veyra_module_binding_table* table,
    const char* module_name,
    const char* symbol_name) {
    const veyra_module_binding_entry* entry;

    if (table == NULL ||
        !veyra_module_bindings_is_valid_string(module_name) ||
        !veyra_module_bindings_is_valid_string(symbol_name)) {
        return NULL;
    }

    entry = veyra_module_bindings_find_entry(table, module_name);
    if (entry == NULL || entry->registry == NULL) {
        return NULL;
    }

    return veyra_extern_find(entry->registry, module_name, symbol_name);
}

static veyra_extern_status
veyra_module_bindings_call_in_table(
    veyra_runtime_context* context,
    const veyra_module_binding_table* table,
    const char* module_name,
    const char* symbol_name,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    const veyra_extern_binding* binding;

    if (table == NULL) {
        return VEYRA_EXTERN_STATUS_INVALID_ARGUMENT;
    }

    binding = veyra_module_bindings_find_binding(table, module_name, symbol_name);
    if (binding == NULL) {
        return VEYRA_EXTERN_STATUS_NOT_FOUND;
    }

    return veyra_extern_call(
        context,
        binding,
        args,
        arg_count,
        out_result);
}

/* ========================================================================= */
/* File-local global table                                                   */
/* ========================================================================= */

static veyra_module_binding_table g_veyra_module_bindings = { NULL, 0u, 0u };

/* ========================================================================= */
/* Public module-binding helpers                                             */
/* ========================================================================= */

/*
 * These helpers intentionally live in runtime/bridge/module_bindings.cpp.
 * There is no dedicated public header yet, so this translation unit provides
 * the central module-scoped binding registry used by extern and host bridges.
 */

VEYRA_RUNTIME_API veyra_extern_status
veyra_module_bindings_register_module(
    const char* module_name,
    uint32_t flags) {
    return veyra_module_bindings_register_module_in_table(
        &g_veyra_module_bindings,
        module_name,
        flags);
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_module_bindings_unregister_module(
    const char* module_name) {
    return veyra_module_bindings_unregister_module_in_table(
        &g_veyra_module_bindings,
        module_name);
}

VEYRA_RUNTIME_API void
veyra_module_bindings_clear_all(void) {
    veyra_module_bindings_clear(&g_veyra_module_bindings);
}

VEYRA_RUNTIME_API int
veyra_module_bindings_has_module(
    const char* module_name) {
    return veyra_module_bindings_find_entry(
        &g_veyra_module_bindings,
        module_name) != NULL;
}

VEYRA_RUNTIME_API size_t
veyra_module_bindings_module_count(void) {
    return g_veyra_module_bindings.count;
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_module_bindings_register(
    const veyra_extern_binding* binding) {
    return veyra_module_bindings_register_binding(
        &g_veyra_module_bindings,
        binding);
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_module_bindings_register_function(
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

    return veyra_module_bindings_register(&binding);
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_module_bindings_register_native_address(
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

    return veyra_module_bindings_register(&binding);
}

VEYRA_RUNTIME_API const veyra_extern_binding*
veyra_module_bindings_find(
    const char* module_name,
    const char* symbol_name) {
    return veyra_module_bindings_find_binding(
        &g_veyra_module_bindings,
        module_name,
        symbol_name);
}

VEYRA_RUNTIME_API int
veyra_module_bindings_exists(
    const char* module_name,
    const char* symbol_name) {
    return veyra_module_bindings_find(
        module_name,
        symbol_name) != NULL;
}

VEYRA_RUNTIME_API veyra_extern_status
veyra_module_bindings_call(
    veyra_runtime_context* context,
    const char* module_name,
    const char* symbol_name,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    return veyra_module_bindings_call_in_table(
        context,
        &g_veyra_module_bindings,
        module_name,
        symbol_name,
        args,
        arg_count,
        out_result);
}

#ifdef __cplusplus
} /* extern "C" */
#endif