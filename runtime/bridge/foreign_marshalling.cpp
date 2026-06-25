/*
 * Veyra Runtime
 * foreign_marshalling.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyra_runtime/value.h"
#include "veyra_runtime/abi.h"
#include "veyra_runtime/object.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static int
veyra_foreign_marshalling_is_reference_kind(
    veyra_value_kind kind) {
    switch (kind) {
        case VEYRA_VALUE_KIND_NULL:
            return 1;
        default:
            return 0;
    }
}

static int
veyra_foreign_marshalling_is_integer_kind(
    veyra_value_kind kind) {
    switch (kind) {
        case VEYRA_VALUE_KIND_I8:
        case VEYRA_VALUE_KIND_I16:
        case VEYRA_VALUE_KIND_I32:
        case VEYRA_VALUE_KIND_I64:
        case VEYRA_VALUE_KIND_U8:
        case VEYRA_VALUE_KIND_U16:
        case VEYRA_VALUE_KIND_U32:
        case VEYRA_VALUE_KIND_U64:
        case VEYRA_VALUE_KIND_HANDLE:
            return 1;
        default:
            return 0;
    }
}

static int
veyra_foreign_marshalling_is_float_kind(
    veyra_value_kind kind) {
    switch (kind) {
        case VEYRA_VALUE_KIND_F32:
        case VEYRA_VALUE_KIND_F64:
            return 1;
        default:
            return 0;
    }
}

static int
veyra_foreign_marshalling_is_exact_match(
    veyra_value_kind actual,
    veyra_value_kind expected) {
    return actual == expected;
}

static int
veyra_foreign_marshalling_is_compatible_kind(
    veyra_value_kind actual,
    veyra_value_kind expected) {
    if (veyra_foreign_marshalling_is_exact_match(actual, expected)) {
        return 1;
    }

    if (expected == VEYRA_VALUE_KIND_HANDLE &&
        actual == VEYRA_VALUE_KIND_U64) {
        return 1;
    }

    if (expected == VEYRA_VALUE_KIND_U64 &&
        actual == VEYRA_VALUE_KIND_HANDLE) {
        return 1;
    }

    if (veyra_foreign_marshalling_is_reference_kind(expected) &&
        actual == VEYRA_VALUE_KIND_NULL) {
        return 1;
    }

    if (veyra_foreign_marshalling_is_reference_kind(actual) &&
        expected == VEYRA_VALUE_KIND_NULL) {
        return 1;
    }

    return 0;
}

static veyra_abi_value_class
veyra_foreign_marshalling_classify_kind(
    veyra_value_kind kind) {
    switch (kind) {
        case VEYRA_VALUE_KIND_VOID:
            return VEYRA_ABI_VALUE_CLASS_VOID;

        case VEYRA_VALUE_KIND_BOOL:
        case VEYRA_VALUE_KIND_I8:
        case VEYRA_VALUE_KIND_I16:
        case VEYRA_VALUE_KIND_I32:
        case VEYRA_VALUE_KIND_I64:
        case VEYRA_VALUE_KIND_U8:
        case VEYRA_VALUE_KIND_U16:
        case VEYRA_VALUE_KIND_U32:
        case VEYRA_VALUE_KIND_U64:
        case VEYRA_VALUE_KIND_HANDLE:
            return VEYRA_ABI_VALUE_CLASS_INTEGER;

        case VEYRA_VALUE_KIND_F32:
        case VEYRA_VALUE_KIND_F64:
            return VEYRA_ABI_VALUE_CLASS_FLOATING_POINT;

        case VEYRA_VALUE_KIND_NULL:
            return VEYRA_ABI_VALUE_CLASS_REFERENCE;

        default:
            return VEYRA_ABI_VALUE_CLASS_INVALID;
    }
}

static uint32_t
veyra_foreign_marshalling_default_size_for_kind(
    veyra_value_kind kind) {
    switch (kind) {
        case VEYRA_VALUE_KIND_VOID:
            return 0u;
        case VEYRA_VALUE_KIND_BOOL:
        case VEYRA_VALUE_KIND_I8:
        case VEYRA_VALUE_KIND_U8:
            return 1u;
        case VEYRA_VALUE_KIND_I16:
        case VEYRA_VALUE_KIND_U16:
            return 2u;
        case VEYRA_VALUE_KIND_I32:
        case VEYRA_VALUE_KIND_U32:
        case VEYRA_VALUE_KIND_F32:
            return 4u;
        case VEYRA_VALUE_KIND_I64:
        case VEYRA_VALUE_KIND_U64:
        case VEYRA_VALUE_KIND_HANDLE:
        case VEYRA_VALUE_KIND_F64:
            return 8u;
        case VEYRA_VALUE_KIND_NULL:
            return (uint32_t)sizeof(void*);
        default:
            return 0u;
    }
}

static uint32_t
veyra_foreign_marshalling_default_alignment_for_kind(
    veyra_value_kind kind) {
    uint32_t size = veyra_foreign_marshalling_default_size_for_kind(kind);

    if (size == 0u) {
        return 1u;
    }

    if (size > (uint32_t)sizeof(void*)) {
        return (uint32_t)sizeof(void*);
    }

    return size;
}

static void
veyra_foreign_marshalling_zero_value(
    veyra_value* value) {
    if (value == NULL) {
        return;
    }

    memset(value, 0, sizeof(*value));
    value->kind = VEYRA_VALUE_KIND_INVALID;
}

static int
veyra_foreign_marshalling_validate_value(
    const veyra_value* value) {
    if (value == NULL) {
        return 0;
    }

    return value->kind != VEYRA_VALUE_KIND_INVALID;
}

static int
veyra_foreign_marshalling_validate_type(
    const veyra_abi_type_info* type) {
    if (type == NULL) {
        return 0;
    }

    if (type->value_kind == VEYRA_VALUE_KIND_INVALID) {
        return 0;
    }

    if (type->value_class == VEYRA_ABI_VALUE_CLASS_INVALID) {
        return 0;
    }

    if (type->alignment == 0u) {
        return 0;
    }

    return 1;
}

static void
veyra_foreign_marshalling_fill_type_defaults(
    veyra_abi_type_info* type) {
    if (type == NULL) {
        return;
    }

    if (type->value_class == VEYRA_ABI_VALUE_CLASS_INVALID) {
        type->value_class =
            veyra_foreign_marshalling_classify_kind(type->value_kind);
    }

    if (type->size == 0u &&
        type->value_kind != VEYRA_VALUE_KIND_VOID) {
        type->size =
            veyra_foreign_marshalling_default_size_for_kind(type->value_kind);
    }

    if (type->alignment == 0u) {
        type->alignment =
            veyra_foreign_marshalling_default_alignment_for_kind(type->value_kind);
    }

    if (veyra_foreign_marshalling_is_reference_kind(type->value_kind)) {
    }
}

static int
veyra_foreign_marshalling_copy_value(
    const veyra_value* input,
    veyra_value* output) {
    if (input == NULL || output == NULL) {
        return 0;
    }

    *output = *input;
    return 1;
}

/* ========================================================================= */
/* Public foreign-marshalling helpers                                        */
/* ========================================================================= */

/*
 * These helpers intentionally live in runtime/bridge/foreign_marshalling.cpp
 * even though the current public header surface is spread across value.h and
 * abi.h. They provide a focused conversion/validation layer for extern calls,
 * host calls, and future foreign bridge extensions.
 */

VEYRA_RUNTIME_API int
veyra_foreign_value_classify(
    const veyra_value* value,
    veyra_abi_type_info* out_type) {
    if (!veyra_foreign_marshalling_validate_value(value) ||
        out_type == NULL) {
        return 0;
    }

    memset(out_type, 0, sizeof(*out_type));
    out_type->value_kind = value->kind;
    out_type->value_class =
        veyra_foreign_marshalling_classify_kind(value->kind);
    out_type->size =
        veyra_foreign_marshalling_default_size_for_kind(value->kind);
    out_type->alignment =
        veyra_foreign_marshalling_default_alignment_for_kind(value->kind);

    return out_type->value_class != VEYRA_ABI_VALUE_CLASS_INVALID;
}

VEYRA_RUNTIME_API int
veyra_foreign_value_validate(
    const veyra_value* value,
    const veyra_abi_type_info* expected_type) {
    if (!veyra_foreign_marshalling_validate_value(value) ||
        expected_type == NULL) {
        return 0;
    }

    if (!veyra_foreign_marshalling_validate_type(expected_type)) {
        return 0;
    }

    if (!veyra_foreign_marshalling_is_compatible_kind(
            value->kind,
            expected_type->value_kind)) {
        return 0;
    }

    return 1;
}

VEYRA_RUNTIME_API int
veyra_foreign_value_marshal(
    const veyra_value* input,
    const veyra_abi_type_info* expected_type,
    veyra_value* out_value) {
    if (out_value == NULL) {
        return 0;
    }

    veyra_foreign_marshalling_zero_value(out_value);

    if (!veyra_foreign_marshalling_validate_value(input)) {
        return 0;
    }

    if (expected_type != NULL &&
        !veyra_foreign_value_validate(input, expected_type)) {
        return 0;
    }

    return veyra_foreign_marshalling_copy_value(input, out_value);
}

VEYRA_RUNTIME_API int
veyra_foreign_value_unmarshal(
    const veyra_value* raw_value,
    const veyra_abi_type_info* expected_type,
    veyra_value* out_value) {
    if (out_value == NULL) {
        return 0;
    }

    veyra_foreign_marshalling_zero_value(out_value);

    if (!veyra_foreign_marshalling_validate_value(raw_value)) {
        return 0;
    }

    if (expected_type != NULL &&
        !veyra_foreign_value_validate(raw_value, expected_type)) {
        return 0;
    }

    return veyra_foreign_marshalling_copy_value(raw_value, out_value);
}

VEYRA_RUNTIME_API int
veyra_foreign_arguments_marshal(
    const veyra_value* args,
    size_t arg_count,
    const veyra_abi_type_info* arg_types,
    veyra_value* out_args) {
    size_t i;

    if (arg_count != 0u &&
        (args == NULL || out_args == NULL)) {
        return 0;
    }

    for (i = 0u; i < arg_count; ++i) {
        const veyra_abi_type_info* expected =
            (arg_types != NULL) ? &arg_types[i] : NULL;

        if (!veyra_foreign_value_marshal(
                &args[i],
                expected,
                &out_args[i])) {
            return 0;
        }
    }

    return 1;
}

VEYRA_RUNTIME_API int
veyra_foreign_arguments_unmarshal(
    const veyra_value* raw_args,
    size_t arg_count,
    const veyra_abi_type_info* arg_types,
    veyra_value* out_args) {
    size_t i;

    if (arg_count != 0u &&
        (raw_args == NULL || out_args == NULL)) {
        return 0;
    }

    for (i = 0u; i < arg_count; ++i) {
        const veyra_abi_type_info* expected =
            (arg_types != NULL) ? &arg_types[i] : NULL;

        if (!veyra_foreign_value_unmarshal(
                &raw_args[i],
                expected,
                &out_args[i])) {
            return 0;
        }
    }

    return 1;
}

VEYRA_RUNTIME_API int
veyra_foreign_call_frame_validate(
    const veyra_abi_call_frame* frame) {
    size_t i;

    if (frame == NULL) {
        return 0;
    }

    if (frame->call_kind == VEYRA_ABI_CALL_KIND_INVALID) {
        return 0;
    }

    if (frame->argument_count != 0u && frame->arguments == NULL) {
        return 0;
    }

    if (!veyra_foreign_marshalling_validate_type(&frame->return_type) &&
        frame->return_type.value_kind != VEYRA_VALUE_KIND_INVALID) {
        return 0;
    }

    for (i = 0u; i < frame->argument_count; ++i) {
        if (!veyra_foreign_marshalling_validate_value(reinterpret_cast<const veyra_value*>(&frame->arguments[i]))) {
            return 0;
        }
    }

    return 1;
}

VEYRA_RUNTIME_API void
veyra_foreign_type_info_init_from_value_kind(
    veyra_value_kind kind,
    veyra_abi_type_info* out_type) {
    if (out_type == NULL) {
        return;
    }

    memset(out_type, 0, sizeof(*out_type));
    out_type->value_kind = kind;
    out_type->value_class =
        veyra_foreign_marshalling_classify_kind(kind);
    out_type->size =
        veyra_foreign_marshalling_default_size_for_kind(kind);
    out_type->alignment =
        veyra_foreign_marshalling_default_alignment_for_kind(kind);
}

#ifdef __cplusplus
} /* extern "C" */
#endif