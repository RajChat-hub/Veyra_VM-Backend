#ifndef VEYRA_RUNTIME_ABI_H
#define VEYRA_RUNTIME_ABI_H

#ifndef VEYRA_RUNTIME_API
#  if defined(_WIN32) || defined(__CYGWIN__)
#    ifdef VEYRA_RUNTIME_BUILD_DLL
#      define VEYRA_RUNTIME_API __declspec(dllexport)
#    elif defined(VEYRA_RUNTIME_USE_DLL)
#      define VEYRA_RUNTIME_API __declspec(dllimport)
#    else
#      define VEYRA_RUNTIME_API
#    endif
#  else
#    define VEYRA_RUNTIME_API __attribute__((visibility("default")))
#  endif
#endif

#ifndef VEYRA_RUNTIME_LOCAL
#  if defined(_WIN32) || defined(__CYGWIN__)
#    define VEYRA_RUNTIME_LOCAL
#  else
#    define VEYRA_RUNTIME_LOCAL __attribute__((visibility("hidden")))
#  endif
#endif


/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/value.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Opaque handles                                                            */
/* ========================================================================= */

typedef struct veyra_runtime_context veyra_runtime_context;
typedef struct veyra_runtime_object veyra_runtime_object;

/* ========================================================================= */
/* ABI status                                                                */
/* ========================================================================= */

typedef enum veyra_abi_status {
    VEYRA_ABI_STATUS_OK = 0,
    VEYRA_ABI_STATUS_INVALID_ARGUMENT,
    VEYRA_ABI_STATUS_INVALID_VALUE,
    VEYRA_ABI_STATUS_INVALID_SIGNATURE,
    VEYRA_ABI_STATUS_INVALID_CALL_FRAME,
    VEYRA_ABI_STATUS_TYPE_MISMATCH,
    VEYRA_ABI_STATUS_MARSHALLING_FAILED,
    VEYRA_ABI_STATUS_UNMARSHALLING_FAILED,
    VEYRA_ABI_STATUS_UNSUPPORTED_OPERATION
} veyra_abi_status;

/* ========================================================================= */
/* ABI call kind                                                             */
/* ========================================================================= */

typedef enum veyra_abi_call_kind {
    VEYRA_ABI_CALL_KIND_INVALID = 0,
    VEYRA_ABI_CALL_KIND_BYTECODE,
    VEYRA_ABI_CALL_KIND_NATIVE,
    VEYRA_ABI_CALL_KIND_EXTERN,
    VEYRA_ABI_CALL_KIND_INTRINSIC
} veyra_abi_call_kind;

/* ========================================================================= */
/* ABI value class                                                           */
/* ========================================================================= */

typedef enum veyra_abi_value_class {
    VEYRA_ABI_VALUE_CLASS_INVALID = 0,
    VEYRA_ABI_VALUE_CLASS_VOID,
    VEYRA_ABI_VALUE_CLASS_INTEGER,
    VEYRA_ABI_VALUE_CLASS_FLOATING_POINT,
    VEYRA_ABI_VALUE_CLASS_REFERENCE,
    VEYRA_ABI_VALUE_CLASS_AGGREGATE,
    VEYRA_ABI_VALUE_CLASS_INDIRECT
} veyra_abi_value_class;

/* ========================================================================= */
/* ABI type info                                                             */
/* ========================================================================= */

typedef struct veyra_abi_type_info {
    veyra_value_kind value_kind;
    veyra_abi_value_class value_class;
    uint32_t size;
    uint32_t alignment;
    uint32_t flags;
} veyra_abi_type_info;

/* ========================================================================= */
/* ABI flags                                                                 */
/* ========================================================================= */

typedef enum veyra_abi_type_flag {
    VEYRA_ABI_TYPE_FLAG_NONE           = 0,
    VEYRA_ABI_TYPE_FLAG_NULLABLE       = 1u << 0u,
    VEYRA_ABI_TYPE_FLAG_REFERENCE_LIKE = 1u << 1u,
    VEYRA_ABI_TYPE_FLAG_SIGNED         = 1u << 2u,
    VEYRA_ABI_TYPE_FLAG_VARIADIC       = 1u << 3u
} veyra_abi_type_flag;

/* ========================================================================= */
/* ABI argument                                                              */
/* ========================================================================= */

typedef struct veyra_abi_argument {
    veyra_value value;
    veyra_abi_type_info type;
} veyra_abi_argument;

/* ========================================================================= */
/* ABI call frame                                                            */
/* ========================================================================= */

typedef struct veyra_abi_call_frame {
    veyra_abi_call_kind call_kind;
    uint32_t function_index;
    uint32_t module_id;
    uint32_t type_id;
    uint64_t native_entry;

    const veyra_abi_argument* arguments;
    size_t argument_count;

    veyra_value return_value;
    veyra_abi_type_info return_type;
} veyra_abi_call_frame;

/* ========================================================================= */
/* ABI classification                                                        */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_abi_status
veyra_abi_classify_value(
    const veyra_value* value,
    veyra_abi_type_info* out_type);

VEYRA_RUNTIME_API veyra_abi_status
veyra_abi_validate_argument(
    const veyra_value* value,
    const veyra_abi_type_info* expected_type);

/* ========================================================================= */
/* ABI frame validation                                                      */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_abi_status
veyra_abi_validate_call_frame(
    const veyra_abi_call_frame* frame);

/* ========================================================================= */
/* ABI marshalling                                                           */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_abi_status
veyra_abi_marshal_arguments(
    const veyra_abi_call_frame* frame,
    veyra_value* out_values,
    size_t out_capacity,
    size_t* out_count);

VEYRA_RUNTIME_API veyra_abi_status
veyra_abi_unmarshal_return_value(
    const veyra_value* raw_value,
    const veyra_abi_type_info* expected_type,
    veyra_value* out_value);

/* ========================================================================= */
/* ABI defaults                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_abi_type_info
veyra_abi_make_void_type(void);

VEYRA_RUNTIME_API veyra_abi_type_info
veyra_abi_make_type_from_value_kind(
    veyra_value_kind kind);

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API const char*
veyra_abi_status_string(
    veyra_abi_status status);

VEYRA_RUNTIME_API const char*
veyra_abi_call_kind_string(
    veyra_abi_call_kind kind);

VEYRA_RUNTIME_API const char*
veyra_abi_value_class_string(
    veyra_abi_value_class klass);

/* ========================================================================= */
/* Inline helpers                                                            */
/* ========================================================================= */

static inline int
veyra_abi_status_success(veyra_abi_status status) {
    return status == VEYRA_ABI_STATUS_OK;
}

static inline int
veyra_abi_type_flag_is_set(uint32_t flags, veyra_abi_type_flag flag) {
    return (flags & (uint32_t)flag) != 0u;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_ABI_H */
