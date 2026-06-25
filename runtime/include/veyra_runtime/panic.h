#ifndef VEYRA_RUNTIME_PANIC_H
#define VEYRA_RUNTIME_PANIC_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/api.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VEYRA_RT_PANIC_MAX_FRAMES 64u

typedef enum veyra_rt_panic_kind {
    VEYRA_RT_PANIC_KIND_INVALID = 0,
    VEYRA_RT_PANIC_KIND_GENERIC,
    VEYRA_RT_PANIC_KIND_ASSERTION_FAILED,
    VEYRA_RT_PANIC_KIND_UNREACHABLE,
    VEYRA_RT_PANIC_KIND_NULL_DEREFERENCE,
    VEYRA_RT_PANIC_KIND_INDEX_OUT_OF_BOUNDS,
    VEYRA_RT_PANIC_KIND_SLICE_OUT_OF_BOUNDS,
    VEYRA_RT_PANIC_KIND_DIVISION_BY_ZERO,
    VEYRA_RT_PANIC_KIND_ARITHMETIC_OVERFLOW,
    VEYRA_RT_PANIC_KIND_INVALID_CAST,
    VEYRA_RT_PANIC_KIND_INVALID_STATE,
    VEYRA_RT_PANIC_KIND_ALLOCATION_FAILURE,
    VEYRA_RT_PANIC_KIND_NOT_IMPLEMENTED,
    VEYRA_RT_PANIC_KIND_USER
} veyra_rt_panic_kind;

typedef enum veyra_rt_panic_severity {
    VEYRA_RT_PANIC_SEVERITY_INVALID = 0,
    VEYRA_RT_PANIC_SEVERITY_RECOVERABLE,
    VEYRA_RT_PANIC_SEVERITY_FATAL
} veyra_rt_panic_severity;

typedef enum veyra_rt_panic_action {
    VEYRA_RT_PANIC_ACTION_INVALID = 0,
    VEYRA_RT_PANIC_ACTION_IGNORE,
    VEYRA_RT_PANIC_ACTION_REPORT,
    VEYRA_RT_PANIC_ACTION_ABORT,
    VEYRA_RT_PANIC_ACTION_TRAP,
    VEYRA_RT_PANIC_ACTION_THROW_LIKE,
    VEYRA_RT_PANIC_ACTION_CUSTOM
} veyra_rt_panic_action;

typedef enum veyra_rt_panic_flag {
    VEYRA_RT_PANIC_FLAG_NONE = 0,
    VEYRA_RT_PANIC_FLAG_HAS_LOCATION = 1u << 0u,
    VEYRA_RT_PANIC_FLAG_HAS_FUNCTION_NAME = 1u << 1u,
    VEYRA_RT_PANIC_FLAG_HAS_MODULE_NAME = 1u << 2u,
    VEYRA_RT_PANIC_FLAG_HAS_PAYLOAD = 1u << 3u,
    VEYRA_RT_PANIC_FLAG_HAS_BACKTRACE = 1u << 4u,
    VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED = 1u << 5u,
    VEYRA_RT_PANIC_FLAG_USER_VISIBLE = 1u << 6u
} veyra_rt_panic_flag;

typedef enum veyra_rt_panic_status {
    VEYRA_RT_PANIC_STATUS_OK = 0,
    VEYRA_RT_PANIC_STATUS_INVALID_ARGUMENT,
    VEYRA_RT_PANIC_STATUS_HANDLER_REJECTED,
    VEYRA_RT_PANIC_STATUS_UNHANDLED,
    VEYRA_RT_PANIC_STATUS_ABORTED,
    VEYRA_RT_PANIC_STATUS_TRAPPED,
    VEYRA_RT_PANIC_STATUS_INTERNAL_ERROR
} veyra_rt_panic_status;

typedef struct veyra_rt_panic_payload {
    const char* message;
    const char* detail;
    int64_t integer_value;
    uint64_t unsigned_value;
    uintptr_t address_value;
    uint32_t has_integer_value;
    uint32_t has_unsigned_value;
    uint32_t has_address_value;
} veyra_rt_panic_payload;

typedef struct veyra_rt_panic_frame {
    const char* function_name;
    const char* file_path;
    uint32_t line;
    uint32_t column;
    uintptr_t instruction_address;
} veyra_rt_panic_frame;

typedef struct veyra_rt_panic_info {
    uint32_t kind;
    uint32_t severity;
    uint32_t recommended_action;
    uint32_t flags;
    const char* module_name;
    const char* function_name;
    const char* file_path;
    uint32_t line;
    uint32_t column;
    veyra_rt_panic_payload payload;
    const veyra_rt_panic_frame* frames;
    uint32_t frame_count;
} veyra_rt_panic_info;

typedef struct veyra_rt_panic_result {
    uint32_t handled;
    uint32_t action_taken;
    uint32_t status;
    const char* message;
} veyra_rt_panic_result;

typedef struct veyra_rt_panic_stats {
    uint64_t panic_count;
    uint64_t fatal_panic_count;
    uint64_t recoverable_panic_count;
    uint64_t handled_panic_count;
    uint64_t unhandled_panic_count;
} veyra_rt_panic_stats;

typedef veyra_rt_panic_result (VEYRA_RUNTIME_CALL *veyra_rt_panic_handler_fn)(
    const veyra_rt_panic_info* info,
    void* user_data);

VEYRA_RUNTIME_API const char* VEYRA_RUNTIME_CALL
veyra_rt_panic_kind_name(uint32_t kind);

VEYRA_RUNTIME_API const char* VEYRA_RUNTIME_CALL
veyra_rt_panic_severity_name(uint32_t severity);

VEYRA_RUNTIME_API const char* VEYRA_RUNTIME_CALL
veyra_rt_panic_action_name(uint32_t action);

VEYRA_RUNTIME_API const char* VEYRA_RUNTIME_CALL
veyra_rt_panic_status_message(uint32_t status);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_system_initialize(void);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_system_shutdown(void);

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_system_initialized(void);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_reset_stats(void);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_set_handler(veyra_rt_panic_handler_fn handler, void* user_data);

VEYRA_RUNTIME_API veyra_rt_panic_handler_fn VEYRA_RUNTIME_CALL
veyra_rt_panic_get_handler(void);

VEYRA_RUNTIME_API void* VEYRA_RUNTIME_CALL
veyra_rt_panic_get_handler_user_data(void);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_set_abort_on_fatal(int enabled);

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_get_abort_on_fatal(void);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_set_capture_backtrace(int enabled);

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_get_capture_backtrace(void);

VEYRA_RUNTIME_API veyra_rt_panic_stats VEYRA_RUNTIME_CALL
veyra_rt_panic_get_stats(void);

VEYRA_RUNTIME_API uint64_t VEYRA_RUNTIME_CALL
veyra_rt_panic_get_count(void);

VEYRA_RUNTIME_API uint32_t VEYRA_RUNTIME_CALL
veyra_rt_panic_get_last_status(void);

VEYRA_RUNTIME_API const veyra_rt_panic_info* VEYRA_RUNTIME_CALL
veyra_rt_panic_get_last_info(void);

VEYRA_RUNTIME_API const veyra_rt_panic_result* VEYRA_RUNTIME_CALL
veyra_rt_panic_get_last_result(void);

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_info_is_valid(const veyra_rt_panic_info* info);

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_result_handled(const veyra_rt_panic_result* result);

VEYRA_RUNTIME_API veyra_rt_panic_payload VEYRA_RUNTIME_CALL
veyra_rt_make_panic_payload(const char* message, const char* detail);

VEYRA_RUNTIME_API veyra_rt_panic_info VEYRA_RUNTIME_CALL
veyra_rt_make_panic_info(
    uint32_t kind,
    uint32_t severity,
    uint32_t recommended_action,
    const char* message);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_module(
    veyra_rt_panic_info* info,
    const char* module_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_function(
    veyra_rt_panic_info* info,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_location(
    veyra_rt_panic_info* info,
    const char* file_path,
    uint32_t line,
    uint32_t column);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_frames(
    veyra_rt_panic_info* info,
    const veyra_rt_panic_frame* frames,
    uint32_t frame_count);

VEYRA_RUNTIME_API veyra_rt_panic_result VEYRA_RUNTIME_CALL
veyra_rt_panic_raise(const veyra_rt_panic_info* info);

VEYRA_RUNTIME_API veyra_rt_panic_result VEYRA_RUNTIME_CALL
veyra_rt_panic_raise_message(uint32_t kind, const char* message);

VEYRA_RUNTIME_API veyra_rt_panic_result VEYRA_RUNTIME_CALL
veyra_rt_panic_raise_at(
    uint32_t kind,
    const char* message,
    const char* file_path,
    uint32_t line,
    uint32_t column);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_abort(const veyra_rt_panic_info* info);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_trap(const veyra_rt_panic_info* info);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_assert_failed(
    const char* expression_text,
    const char* message,
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_null_dereference(
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_index_out_of_bounds(
    uint64_t index_value,
    uint64_t bound_value,
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_slice_out_of_bounds(
    uint64_t index_value,
    uint64_t size_value,
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_division_by_zero(
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_arithmetic_overflow(
    const char* operation_name,
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_unreachable(
    const char* message,
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_not_implemented(
    const char* feature_name,
    const char* file_path,
    uint32_t line,
    uint32_t column,
    const char* function_name);

#define VEYRA_RUNTIME_PANIC(ctx, msg)                                      \
    do {                                                                   \
        (void)(ctx);                                                        \
        (void)veyra_rt_panic_raise_message(VEYRA_RT_PANIC_KIND_GENERIC,    \
                                           (msg));                          \
    } while (0)

static inline int
veyra_rt_panic_flag_is_set(uint32_t flags, uint32_t flag) {
    return (flags & flag) != 0u;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_PANIC_H */
