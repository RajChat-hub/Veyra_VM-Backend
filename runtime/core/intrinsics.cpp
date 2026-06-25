/*
 * Veyra Runtime - Intrinsics
 */

#include "veyra_runtime/intrinsics.h"
#include "veyra_runtime/runtime.h"
#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================= */
/* Runtime-local forward declarations                                        */
/* ========================================================================= */

typedef struct veyra_runtime_string_object veyra_runtime_string_object;
typedef struct veyra_runtime_array_object veyra_runtime_array_object;

extern "C" const char*
veyra_reflection_string_data(
    const veyra_runtime_object* object);

extern "C" size_t
veyra_reflection_string_length_of_object(
    const veyra_runtime_object* object);

extern "C" size_t
veyra_reflection_array_size(
    const veyra_runtime_object* object);

extern "C" const veyra_value*
veyra_array_object_get(
    const veyra_runtime_array_object* object,
    size_t index);

extern "C" int
veyra_array_object_set(
    veyra_runtime_array_object* object,
    size_t index,
    const veyra_value* value);

extern "C" int
veyra_array_object_push(
    veyra_runtime_array_object* object,
    const veyra_value* value);

extern "C" veyra_runtime_string_object*
veyra_string_object_create(
    veyra_runtime_context* context,
    const char* text);

extern "C" veyra_runtime_string_object*
veyra_value_as_string_object(
    const veyra_value* value);

extern "C" veyra_runtime_array_object*
veyra_value_as_array_object(
    const veyra_value* value);

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static size_t
veyra_intrinsic_cstr_len(const char* text) {
    size_t n = 0u;
    if (text == NULL) {
        return 0u;
    }
    while (text[n] != '\0') {
        ++n;
    }
    return n;
}

static int
veyra_intrinsic_streq(
    const char* a,
    const char* b) {
    if (a == NULL || b == NULL) {
        return a == b;
    }
    return strcmp(a, b) == 0;
}

static void
veyra_intrinsic_print_value(
    const veyra_value* value) {
    veyra_runtime_object* object = NULL;

    if (value == NULL) {
        fputs("<null-value>", stdout);
        return;
    }

    switch (value->kind) {
        case VEYRA_VALUE_KIND_VOID:
            fputs("void", stdout);
            break;
        case VEYRA_VALUE_KIND_BOOL:
            fputs(veyra_value_as_bool(value) ? "true" : "false", stdout);
            break;
        case VEYRA_VALUE_KIND_I8:
            fprintf(stdout, "%d", (int)veyra_value_as_i8(value));
            break;
        case VEYRA_VALUE_KIND_I16:
            fprintf(stdout, "%d", (int)veyra_value_as_i16(value));
            break;
        case VEYRA_VALUE_KIND_I32:
            fprintf(stdout, "%d", veyra_value_as_i32(value));
            break;
        case VEYRA_VALUE_KIND_I64:
            fprintf(stdout, "%lld", (long long)veyra_value_as_i64(value));
            break;
        case VEYRA_VALUE_KIND_U8:
            fprintf(stdout, "%u", (unsigned int)veyra_value_as_u8(value));
            break;
        case VEYRA_VALUE_KIND_U16:
            fprintf(stdout, "%u", (unsigned int)veyra_value_as_u16(value));
            break;
        case VEYRA_VALUE_KIND_U32:
            fprintf(stdout, "%u", (unsigned int)veyra_value_as_u32(value));
            break;
        case VEYRA_VALUE_KIND_U64:
            fprintf(stdout, "%llu", (unsigned long long)veyra_value_as_u64(value));
            break;
        case VEYRA_VALUE_KIND_F32:
            fprintf(stdout, "%g", (double)veyra_value_as_f32(value));
            break;
        case VEYRA_VALUE_KIND_F64:
            fprintf(stdout, "%g", veyra_value_as_f64(value));
            break;
        case VEYRA_VALUE_KIND_NULL:
            fputs("null", stdout);
            break;
        case VEYRA_VALUE_KIND_STRING_REF:
            object = veyra_value_as_object(value);
            fputs(veyra_reflection_string_data(object), stdout);
            break;
        case VEYRA_VALUE_KIND_OBJECT_REF:
        case VEYRA_VALUE_KIND_FUNCTION_REF:
        case VEYRA_VALUE_KIND_TYPE_REF:
            object = veyra_value_as_object(value);
            if (object == NULL) {
                fputs("null", stdout);
            } else {
                fprintf(
                    stdout,
                    "<%s@%p>",
                    veyra_object_kind_string(veyra_object_get_kind(object)),
                    (void*)object);
            }
            break;
        case VEYRA_VALUE_KIND_INVALID:
        default:
            fputs("<invalid>", stdout);
            break;
    }
}

static veyra_intrinsic_status
veyra_intrinsic_expect_argc(
    size_t arg_count,
    size_t expected) {
    return arg_count == expected
        ? VEYRA_INTRINSIC_STATUS_OK
        : VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
}

static veyra_intrinsic_status
veyra_intrinsic_panic(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    const char* message = "panic";

    (void)out_result;

    if (arg_count >= 1u && args != NULL) {
        if (args[0].kind == VEYRA_VALUE_KIND_STRING_REF) {
            message = veyra_reflection_string_data(veyra_value_as_object(&args[0]));
        }
    }

    VEYRA_RUNTIME_PANIC(context, message);
    return VEYRA_INTRINSIC_STATUS_PANIC;
}

static veyra_intrinsic_status
veyra_intrinsic_abort(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    const char* message = "abort";

    (void)args;
    (void)arg_count;
    (void)out_result;

    if (arg_count >= 1u && args != NULL && args[0].kind == VEYRA_VALUE_KIND_STRING_REF) {
        message = veyra_reflection_string_data(veyra_value_as_object(&args[0]));
    }

    veyra_runtime_abort(context, message);
    return VEYRA_INTRINSIC_STATUS_PANIC;
}

static veyra_intrinsic_status
veyra_intrinsic_print(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    size_t i = 0u;

    (void)context;

    if (out_result != NULL) {
        *out_result = veyra_value_make_void();
    }

    if (args == NULL && arg_count != 0u) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0; i < arg_count; ++i) {
        if (i != 0u) {
            fputc(' ', stdout);
        }
        veyra_intrinsic_print_value(&args[i]);
    }

    fflush(stdout);
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_println(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_intrinsic_status status =
        veyra_intrinsic_print(context, args, arg_count, out_result);
    if (!veyra_intrinsic_status_success(status)) {
        return status;
    }
    fputc('\n', stdout);
    fflush(stdout);
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_string_length(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_runtime_object* object = NULL;

    (void)context;

    if (veyra_intrinsic_expect_argc(arg_count, 1u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    if (args[0].kind != VEYRA_VALUE_KIND_STRING_REF) {
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    }

    object = veyra_value_as_object(&args[0]);
    *out_result = veyra_value_make_u64(
        (uint64_t)veyra_reflection_string_length_of_object(object));
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_string_concat(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    const char* a = NULL;
    const char* b = NULL;
    size_t len_a = 0u;
    size_t len_b = 0u;
    char* joined = NULL;
    veyra_runtime_string_object* str_obj = NULL;

    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL || context == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    if (args[0].kind != VEYRA_VALUE_KIND_STRING_REF ||
        args[1].kind != VEYRA_VALUE_KIND_STRING_REF) {
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    }

    a = veyra_reflection_string_data(veyra_value_as_object(&args[0]));
    b = veyra_reflection_string_data(veyra_value_as_object(&args[1]));
    len_a = veyra_intrinsic_cstr_len(a);
    len_b = veyra_intrinsic_cstr_len(b);

    joined = (char*)veyra_runtime_alloc(context, len_a + len_b + 1u, 1u);
    if (joined == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_STATE;
    }

    memcpy(joined, a, len_a);
    memcpy(joined + len_a, b, len_b);
    joined[len_a + len_b] = '\0';

    str_obj = veyra_string_object_create(context, joined);
    veyra_runtime_free(context, joined, len_a + len_b + 1u, 1u);

    if (str_obj == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_STATE;
    }

    *out_result = veyra_value_make_string((veyra_runtime_object*)str_obj);
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_array_length(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_runtime_array_object* array_object = NULL;

    (void)context;

    if (veyra_intrinsic_expect_argc(arg_count, 1u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    array_object = veyra_value_as_array_object(&args[0]);
    if (array_object == NULL) {
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    }

    *out_result = veyra_value_make_u64(
        (uint64_t)veyra_reflection_array_size((const veyra_runtime_object*)array_object));
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_array_get(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_runtime_array_object* array_object = NULL;
    uint64_t index = 0u;
    const veyra_value* element = NULL;

    (void)context;

    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    array_object = veyra_value_as_array_object(&args[0]);
    if (array_object == NULL || !veyra_value_is_numeric(&args[1])) {
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    }

    index = veyra_value_as_u64(&args[1]);
    element = veyra_array_object_get(array_object, (size_t)index);
    if (element == NULL) {
        return VEYRA_INTRINSIC_STATUS_OUT_OF_BOUNDS;
    }

    *out_result = *element;
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_array_set(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_runtime_array_object* array_object = NULL;
    uint64_t index = 0u;

    (void)context;

    if (veyra_intrinsic_expect_argc(arg_count, 3u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    array_object = veyra_value_as_array_object(&args[0]);
    if (array_object == NULL || !veyra_value_is_numeric(&args[1])) {
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    }

    index = veyra_value_as_u64(&args[1]);
    if (!veyra_array_object_set(array_object, (size_t)index, &args[2])) {
        return VEYRA_INTRINSIC_STATUS_OUT_OF_BOUNDS;
    }

    *out_result = veyra_value_make_void();
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_array_push(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    veyra_runtime_array_object* array_object = NULL;

    (void)context;

    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    array_object = veyra_value_as_array_object(&args[0]);
    if (array_object == NULL) {
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    }

    if (!veyra_array_object_push(array_object, &args[1])) {
        return VEYRA_INTRINSIC_STATUS_INVALID_STATE;
    }

    *out_result = veyra_value_make_void();
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_ref_eq(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    (void)context;

    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    *out_result = veyra_value_make_bool(
        veyra_value_as_object(&args[0]) == veyra_value_as_object(&args[1]));
    return VEYRA_INTRINSIC_STATUS_OK;
}

static veyra_intrinsic_status
veyra_intrinsic_value_eq(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    (void)context;

    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) {
        return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    }

    *out_result = veyra_value_make_bool(
        veyra_value_equals(&args[0], &args[1]));
    return VEYRA_INTRINSIC_STATUS_OK;
}

#define VEYRA_DEFINE_BINOP_I32(name_, op_)                                      \
static veyra_intrinsic_status name_(                                            \
    veyra_runtime_context* context,                                             \
    const veyra_value* args,                                                    \
    size_t arg_count,                                                           \
    veyra_value* out_result) {                                                  \
    int32_t a, b;                                                               \
    (void)context;                                                              \
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK || \
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT; \
    if (args[0].kind != VEYRA_VALUE_KIND_I32 || args[1].kind != VEYRA_VALUE_KIND_I32) \
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;                            \
    a = veyra_value_as_i32(&args[0]);                                           \
    b = veyra_value_as_i32(&args[1]);                                           \
    *out_result = veyra_value_make_i32((int32_t)(a op_ b));                     \
    return VEYRA_INTRINSIC_STATUS_OK;                                           \
}

#define VEYRA_DEFINE_BINOP_I64(name_, op_)                                      \
static veyra_intrinsic_status name_(                                            \
    veyra_runtime_context* context,                                             \
    const veyra_value* args,                                                    \
    size_t arg_count,                                                           \
    veyra_value* out_result) {                                                  \
    int64_t a, b;                                                               \
    (void)context;                                                              \
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK || \
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT; \
    if (args[0].kind != VEYRA_VALUE_KIND_I64 || args[1].kind != VEYRA_VALUE_KIND_I64) \
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;                            \
    a = veyra_value_as_i64(&args[0]);                                           \
    b = veyra_value_as_i64(&args[1]);                                           \
    *out_result = veyra_value_make_i64((int64_t)(a op_ b));                     \
    return VEYRA_INTRINSIC_STATUS_OK;                                           \
}

#define VEYRA_DEFINE_BINOP_F32(name_, op_)                                      \
static veyra_intrinsic_status name_(                                            \
    veyra_runtime_context* context,                                             \
    const veyra_value* args,                                                    \
    size_t arg_count,                                                           \
    veyra_value* out_result) {                                                  \
    float a, b;                                                                 \
    (void)context;                                                              \
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK || \
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT; \
    if (args[0].kind != VEYRA_VALUE_KIND_F32 || args[1].kind != VEYRA_VALUE_KIND_F32) \
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;                            \
    a = veyra_value_as_f32(&args[0]);                                           \
    b = veyra_value_as_f32(&args[1]);                                           \
    *out_result = veyra_value_make_f32((float)(a op_ b));                       \
    return VEYRA_INTRINSIC_STATUS_OK;                                           \
}

#define VEYRA_DEFINE_BINOP_F64(name_, op_)                                      \
static veyra_intrinsic_status name_(                                            \
    veyra_runtime_context* context,                                             \
    const veyra_value* args,                                                    \
    size_t arg_count,                                                           \
    veyra_value* out_result) {                                                  \
    double a, b;                                                                \
    (void)context;                                                              \
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK || \
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT; \
    if (args[0].kind != VEYRA_VALUE_KIND_F64 || args[1].kind != VEYRA_VALUE_KIND_F64) \
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;                            \
    a = veyra_value_as_f64(&args[0]);                                           \
    b = veyra_value_as_f64(&args[1]);                                           \
    *out_result = veyra_value_make_f64((double)(a op_ b));                      \
    return VEYRA_INTRINSIC_STATUS_OK;                                           \
}

VEYRA_DEFINE_BINOP_I32(veyra_intrinsic_i32_add, +)
VEYRA_DEFINE_BINOP_I32(veyra_intrinsic_i32_sub, -)
VEYRA_DEFINE_BINOP_I32(veyra_intrinsic_i32_mul, *)

static veyra_intrinsic_status
veyra_intrinsic_i32_div(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    int32_t a, b;
    (void)context;
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    if (args[0].kind != VEYRA_VALUE_KIND_I32 || args[1].kind != VEYRA_VALUE_KIND_I32)
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    a = veyra_value_as_i32(&args[0]);
    b = veyra_value_as_i32(&args[1]);
    if (b == 0) return VEYRA_INTRINSIC_STATUS_DIVIDE_BY_ZERO;
    *out_result = veyra_value_make_i32(a / b);
    return VEYRA_INTRINSIC_STATUS_OK;
}

VEYRA_DEFINE_BINOP_I64(veyra_intrinsic_i64_add, +)
VEYRA_DEFINE_BINOP_I64(veyra_intrinsic_i64_sub, -)
VEYRA_DEFINE_BINOP_I64(veyra_intrinsic_i64_mul, *)

static veyra_intrinsic_status
veyra_intrinsic_i64_div(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    int64_t a, b;
    (void)context;
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    if (args[0].kind != VEYRA_VALUE_KIND_I64 || args[1].kind != VEYRA_VALUE_KIND_I64)
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    a = veyra_value_as_i64(&args[0]);
    b = veyra_value_as_i64(&args[1]);
    if (b == 0) return VEYRA_INTRINSIC_STATUS_DIVIDE_BY_ZERO;
    *out_result = veyra_value_make_i64(a / b);
    return VEYRA_INTRINSIC_STATUS_OK;
}

VEYRA_DEFINE_BINOP_F32(veyra_intrinsic_f32_add, +)
VEYRA_DEFINE_BINOP_F32(veyra_intrinsic_f32_sub, -)
VEYRA_DEFINE_BINOP_F32(veyra_intrinsic_f32_mul, *)

static veyra_intrinsic_status
veyra_intrinsic_f32_div(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    float a, b;
    (void)context;
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    if (args[0].kind != VEYRA_VALUE_KIND_F32 || args[1].kind != VEYRA_VALUE_KIND_F32)
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    a = veyra_value_as_f32(&args[0]);
    b = veyra_value_as_f32(&args[1]);
    if (b == 0.0f) return VEYRA_INTRINSIC_STATUS_DIVIDE_BY_ZERO;
    *out_result = veyra_value_make_f32(a / b);
    return VEYRA_INTRINSIC_STATUS_OK;
}

VEYRA_DEFINE_BINOP_F64(veyra_intrinsic_f64_add, +)
VEYRA_DEFINE_BINOP_F64(veyra_intrinsic_f64_sub, -)
VEYRA_DEFINE_BINOP_F64(veyra_intrinsic_f64_mul, *)

static veyra_intrinsic_status
veyra_intrinsic_f64_div(
    veyra_runtime_context* context,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    double a, b;
    (void)context;
    if (veyra_intrinsic_expect_argc(arg_count, 2u) != VEYRA_INTRINSIC_STATUS_OK ||
        args == NULL || out_result == NULL) return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
    if (args[0].kind != VEYRA_VALUE_KIND_F64 || args[1].kind != VEYRA_VALUE_KIND_F64)
        return VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH;
    a = veyra_value_as_f64(&args[0]);
    b = veyra_value_as_f64(&args[1]);
    if (b == 0.0) return VEYRA_INTRINSIC_STATUS_DIVIDE_BY_ZERO;
    *out_result = veyra_value_make_f64(a / b);
    return VEYRA_INTRINSIC_STATUS_OK;
}

/* ========================================================================= */
/* Descriptor table                                                          */
/* ========================================================================= */

typedef struct veyra_intrinsic_entry {
    veyra_intrinsic_info info;
    veyra_intrinsic_fn fn;
} veyra_intrinsic_entry;

static const veyra_intrinsic_entry g_veyra_intrinsics[] = {
    {{ VEYRA_INTRINSIC_PANIC,         "panic",         0u, 1u, 0u }, veyra_intrinsic_panic},
    {{ VEYRA_INTRINSIC_ABORT,         "abort",         0u, 1u, 0u }, veyra_intrinsic_abort},
    {{ VEYRA_INTRINSIC_PRINT,         "print",         0u, UINT32_MAX, (uint32_t)VEYRA_INTRINSIC_FLAG_VARIADIC | (uint32_t)VEYRA_INTRINSIC_FLAG_RUNTIME_BOUND }, veyra_intrinsic_print},
    {{ VEYRA_INTRINSIC_PRINTLN,       "println",       0u, UINT32_MAX, (uint32_t)VEYRA_INTRINSIC_FLAG_VARIADIC | (uint32_t)VEYRA_INTRINSIC_FLAG_RUNTIME_BOUND }, veyra_intrinsic_println},
    {{ VEYRA_INTRINSIC_STRING_LENGTH, "string.length", 1u, 1u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE }, veyra_intrinsic_string_length},
    {{ VEYRA_INTRINSIC_STRING_CONCAT, "string.concat", 2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_RUNTIME_BOUND }, veyra_intrinsic_string_concat},
    {{ VEYRA_INTRINSIC_ARRAY_LENGTH,  "array.length",  1u, 1u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE }, veyra_intrinsic_array_length},
    {{ VEYRA_INTRINSIC_ARRAY_GET,     "array.get",     2u, 2u, 0u }, veyra_intrinsic_array_get},
    {{ VEYRA_INTRINSIC_ARRAY_SET,     "array.set",     3u, 3u, 0u }, veyra_intrinsic_array_set},
    {{ VEYRA_INTRINSIC_ARRAY_PUSH,    "array.push",    2u, 2u, 0u }, veyra_intrinsic_array_push},
    {{ VEYRA_INTRINSIC_REF_EQ,        "ref.eq",        2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_ref_eq},
    {{ VEYRA_INTRINSIC_VALUE_EQ,      "value.eq",      2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_value_eq},
    {{ VEYRA_INTRINSIC_I32_ADD,       "i32.add",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_i32_add},
    {{ VEYRA_INTRINSIC_I32_SUB,       "i32.sub",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_i32_sub},
    {{ VEYRA_INTRINSIC_I32_MUL,       "i32.mul",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_i32_mul},
    {{ VEYRA_INTRINSIC_I32_DIV,       "i32.div",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE }, veyra_intrinsic_i32_div},
    {{ VEYRA_INTRINSIC_I64_ADD,       "i64.add",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_i64_add},
    {{ VEYRA_INTRINSIC_I64_SUB,       "i64.sub",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_i64_sub},
    {{ VEYRA_INTRINSIC_I64_MUL,       "i64.mul",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_i64_mul},
    {{ VEYRA_INTRINSIC_I64_DIV,       "i64.div",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE }, veyra_intrinsic_i64_div},
    {{ VEYRA_INTRINSIC_F32_ADD,       "f32.add",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_f32_add},
    {{ VEYRA_INTRINSIC_F32_SUB,       "f32.sub",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_f32_sub},
    {{ VEYRA_INTRINSIC_F32_MUL,       "f32.mul",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_f32_mul},
    {{ VEYRA_INTRINSIC_F32_DIV,       "f32.div",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE }, veyra_intrinsic_f32_div},
    {{ VEYRA_INTRINSIC_F64_ADD,       "f64.add",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_f64_add},
    {{ VEYRA_INTRINSIC_F64_SUB,       "f64.sub",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_f64_sub},
    {{ VEYRA_INTRINSIC_F64_MUL,       "f64.mul",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE | (uint32_t)VEYRA_INTRINSIC_FLAG_NO_PANIC }, veyra_intrinsic_f64_mul},
    {{ VEYRA_INTRINSIC_F64_DIV,       "f64.div",       2u, 2u, (uint32_t)VEYRA_INTRINSIC_FLAG_PURE }, veyra_intrinsic_f64_div}
};

static const size_t g_veyra_intrinsic_count =
    sizeof(g_veyra_intrinsics) / sizeof(g_veyra_intrinsics[0]);

static const veyra_intrinsic_entry*
veyra_intrinsic_find_entry(
    veyra_intrinsic_id id) {
    size_t i = 0u;
    for (i = 0; i < g_veyra_intrinsic_count; ++i) {
        if (g_veyra_intrinsics[i].info.id == id) {
            return &g_veyra_intrinsics[i];
        }
    }
    return NULL;
}

/* ========================================================================= */
/* Public API                                                                */
/* ========================================================================= */

const veyra_intrinsic_info*
veyra_intrinsic_get_info(
    veyra_intrinsic_id id) {
    const veyra_intrinsic_entry* entry = veyra_intrinsic_find_entry(id);
    return entry != NULL ? &entry->info : NULL;
}

veyra_intrinsic_id
veyra_intrinsic_parse(
    const char* name) {
    size_t i = 0u;

    if (name == NULL || *name == '\0') {
        return VEYRA_INTRINSIC_INVALID;
    }

    for (i = 0; i < g_veyra_intrinsic_count; ++i) {
        if (veyra_intrinsic_streq(g_veyra_intrinsics[i].info.name, name)) {
            return g_veyra_intrinsics[i].info.id;
        }
    }

    return VEYRA_INTRINSIC_INVALID;
}

const char*
veyra_intrinsic_name(
    veyra_intrinsic_id id) {
    const veyra_intrinsic_info* info = veyra_intrinsic_get_info(id);
    return info != NULL ? info->name : "invalid";
}

int
veyra_intrinsic_is_valid(
    veyra_intrinsic_id id) {
    return veyra_intrinsic_get_info(id) != NULL;
}

veyra_intrinsic_fn
veyra_intrinsic_get_function(
    veyra_intrinsic_id id) {
    const veyra_intrinsic_entry* entry = veyra_intrinsic_find_entry(id);
    return entry != NULL ? entry->fn : NULL;
}

veyra_intrinsic_status
veyra_intrinsic_call(
    veyra_runtime_context* context,
    veyra_intrinsic_id id,
    const veyra_value* args,
    size_t arg_count,
    veyra_value* out_result) {
    const veyra_intrinsic_entry* entry = veyra_intrinsic_find_entry(id);

    if (entry == NULL || entry->fn == NULL) {
        return VEYRA_INTRINSIC_STATUS_UNSUPPORTED;
    }

    if (arg_count < (size_t)entry->info.min_arity ||
        arg_count > (size_t)entry->info.max_arity) {
        if (!veyra_intrinsic_flag_is_set(
                entry->info.flags,
                VEYRA_INTRINSIC_FLAG_VARIADIC)) {
            return VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT;
        }
    }

    return entry->fn(context, args, arg_count, out_result);
}

const char*
veyra_intrinsic_status_string(
    veyra_intrinsic_status status) {
    switch (status) {
        case VEYRA_INTRINSIC_STATUS_OK:
            return "ok";
        case VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT:
            return "invalid-argument";
        case VEYRA_INTRINSIC_STATUS_INVALID_STATE:
            return "invalid-state";
        case VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH:
            return "type-mismatch";
        case VEYRA_INTRINSIC_STATUS_OUT_OF_BOUNDS:
            return "out-of-bounds";
        case VEYRA_INTRINSIC_STATUS_DIVIDE_BY_ZERO:
            return "divide-by-zero";
        case VEYRA_INTRINSIC_STATUS_PANIC:
            return "panic";
        case VEYRA_INTRINSIC_STATUS_UNSUPPORTED:
            return "unsupported";
        default:
            return "unknown";
    }
}