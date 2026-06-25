#ifndef VEYRA_RUNTIME_PANIC_H
#define VEYRA_RUNTIME_PANIC_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Opaque handles                                                            */
/* ========================================================================= */

typedef struct veyra_runtime_context veyra_runtime_context;

/* ========================================================================= */
/* Panic severity                                                            */
/* ========================================================================= */

typedef enum veyra_panic_severity {
    VEYRA_PANIC_SEVERITY_NOTE = 0,
    VEYRA_PANIC_SEVERITY_WARNING,
    VEYRA_PANIC_SEVERITY_ERROR,
    VEYRA_PANIC_SEVERITY_FATAL
} veyra_panic_severity;

/* ========================================================================= */
/* Panic flags                                                               */
/* ========================================================================= */

typedef enum veyra_panic_flag {
    VEYRA_PANIC_FLAG_NONE            = 0,
    VEYRA_PANIC_FLAG_ABORT_PROCESS   = 1u << 0u,
    VEYRA_PANIC_FLAG_BREAK_IN_DEBUG  = 1u << 1u,
    VEYRA_PANIC_FLAG_CAPTURE_CONTEXT = 1u << 2u
} veyra_panic_flag;

/* ========================================================================= */
/* Panic information                                                         */
/* ========================================================================= */

typedef struct veyra_panic_info {
    const char* message;
    const char* file;
    const char* function;
    uint32_t line;
    uint32_t flags;
    veyra_panic_severity severity;
    uint64_t reserved0;
    uint64_t reserved1;
} veyra_panic_info;

/* ========================================================================= */
/* Panic handler                                                             */
/* ========================================================================= */

typedef void (*veyra_panic_handler_fn)(
    veyra_runtime_context* context,
    const veyra_panic_info* info,
    void* user_data);

/* ========================================================================= */
/* Panic handler registration                                                */
/* ========================================================================= */

VEYRA_RUNTIME_API void
veyra_runtime_set_panic_handler(
    veyra_runtime_context* context,
    veyra_panic_handler_fn handler,
    void* user_data);

VEYRA_RUNTIME_API veyra_panic_handler_fn
veyra_runtime_get_panic_handler(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API void*
veyra_runtime_get_panic_handler_user_data(
    veyra_runtime_context* context);

/* ========================================================================= */
/* Panic dispatch                                                            */
/* ========================================================================= */

VEYRA_RUNTIME_API void
veyra_runtime_panic(
    veyra_runtime_context* context,
    const veyra_panic_info* info);

VEYRA_RUNTIME_API void
veyra_runtime_panic_message(
    veyra_runtime_context* context,
    const char* message);

VEYRA_RUNTIME_API void
veyra_runtime_panic_message_at(
    veyra_runtime_context* context,
    const char* message,
    const char* file,
    uint32_t line,
    const char* function);

/* ========================================================================= */
/* Default panic behavior                                                    */
/* ========================================================================= */

VEYRA_RUNTIME_API void
veyra_runtime_default_panic_handler(
    veyra_runtime_context* context,
    const veyra_panic_info* info,
    void* user_data);

/* ========================================================================= */
/* Helper macros                                                             */
/* ========================================================================= */

#define VEYRA_RUNTIME_PANIC(ctx, msg) \
    veyra_runtime_panic_message_at((ctx), (msg), __FILE__, (uint32_t)__LINE__, __func__)

#define VEYRA_RUNTIME_PANIC_FATAL(ctx, msg)                \
    do {                                                   \
        veyra_panic_info _veyra_panic_info;                \
        _veyra_panic_info.message = (msg);                 \
        _veyra_panic_info.file = __FILE__;                 \
        _veyra_panic_info.function = __func__;             \
        _veyra_panic_info.line = (uint32_t)__LINE__;       \
        _veyra_panic_info.flags =                          \
            (uint32_t)VEYRA_PANIC_FLAG_ABORT_PROCESS;      \
        _veyra_panic_info.severity =                       \
            VEYRA_PANIC_SEVERITY_FATAL;                    \
        _veyra_panic_info.reserved0 = 0;                   \
        _veyra_panic_info.reserved1 = 0;                   \
        veyra_runtime_panic((ctx), &_veyra_panic_info);    \
    } while (0)

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

static inline int
veyra_panic_flag_is_set(uint32_t flags, veyra_panic_flag flag) {
    return (flags & (uint32_t)flag) != 0u;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_PANIC_H */