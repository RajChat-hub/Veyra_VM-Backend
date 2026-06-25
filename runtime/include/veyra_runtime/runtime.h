#ifndef VEYRA_RUNTIME_RUNTIME_H
#define VEYRA_RUNTIME_RUNTIME_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/alloc.h"
#include "veyra_runtime/heap.h"
#include "veyra_runtime/panic.h"
#include "veyra_runtime/abi.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/object.h"
#include "veyra_runtime/intrinsics.h"
#include "veyra_runtime/extern_bridge.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Version contract                                                          */
/* ========================================================================= */

#define VEYRA_RUNTIME_VERSION_MAJOR 0
#define VEYRA_RUNTIME_VERSION_MINOR 1
#define VEYRA_RUNTIME_VERSION_PATCH 0

#define VEYRA_RUNTIME_VERSION_STRING "0.1.0"
#define VEYRA_RUNTIME_NAME "Veyra Runtime"
#define VEYRA_RUNTIME_SHORT_NAME "veyra_runtime"

/* ========================================================================= */
/* Build visibility                                                          */
/* ========================================================================= */

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(VEYRA_RUNTIME_BUILD_SHARED)
#    if defined(VEYRA_RUNTIME_BUILDING_LIBRARY)
#      define VEYRA_RUNTIME_API __declspec(dllexport)
#    else
#      define VEYRA_RUNTIME_API __declspec(dllimport)
#    endif
#  else
#    define VEYRA_RUNTIME_API
#  endif
#else
#  if defined(__GNUC__) || defined(__clang__)
#    if !defined(VEYRA_RUNTIME_API)
#      define VEYRA_RUNTIME_API __attribute__((visibility("default")))
#    endif
#  else
#    if !defined(VEYRA_RUNTIME_API)
#      define VEYRA_RUNTIME_API
#    endif
#  endif
#endif

/* ========================================================================= */
/* Opaque handles                                                            */
/* ========================================================================= */

typedef struct veyra_runtime_context veyra_runtime_context;
typedef struct veyra_runtime_heap veyra_runtime_heap;
typedef struct veyra_runtime_object veyra_runtime_object;
typedef struct veyra_extern_registry veyra_extern_registry;

/* ========================================================================= */
/* Runtime status                                                            */
/* ========================================================================= */

typedef enum veyra_runtime_status {
    VEYRA_RUNTIME_STATUS_OK = 0,
    VEYRA_RUNTIME_STATUS_INVALID_ARGUMENT,
    VEYRA_RUNTIME_STATUS_INVALID_STATE,
    VEYRA_RUNTIME_STATUS_OUT_OF_MEMORY,
    VEYRA_RUNTIME_STATUS_ALLOCATION_FAILED,
    VEYRA_RUNTIME_STATUS_HEAP_ERROR,
    VEYRA_RUNTIME_STATUS_ABI_ERROR,
    VEYRA_RUNTIME_STATUS_PANIC,
    VEYRA_RUNTIME_STATUS_EXTERNAL_ERROR
} veyra_runtime_status;

/* ========================================================================= */
/* Runtime flags                                                             */
/* ========================================================================= */

typedef enum veyra_runtime_flag {
    VEYRA_RUNTIME_FLAG_NONE                 = 0,
    VEYRA_RUNTIME_FLAG_AUTO_COLLECT         = 1u << 0u,
    VEYRA_RUNTIME_FLAG_AUTO_REGISTER_ROOTS  = 1u << 1u,
    VEYRA_RUNTIME_FLAG_STRICT_ABI           = 1u << 2u,
    VEYRA_RUNTIME_FLAG_TRACK_STATS          = 1u << 3u
} veyra_runtime_flag;

/* ========================================================================= */
/* Runtime configuration                                                     */
/* ========================================================================= */

typedef struct veyra_runtime_config {
    const veyra_allocator* allocator;
    uint32_t flags;
    uint32_t reserved_flags;
    size_t initial_heap_threshold_bytes;
    uint32_t heap_growth_factor_percent;
    uint32_t abi_version_major;
    uint32_t abi_version_minor;
    uint64_t reserved0;
    uint64_t reserved1;
} veyra_runtime_config;

/* ========================================================================= */
/* Runtime statistics                                                        */
/* ========================================================================= */

typedef struct veyra_runtime_stats {
    uint64_t root_count;
    uint64_t call_depth;
    uint64_t allocations;
    uint64_t collections;
} veyra_runtime_stats;

/* ========================================================================= */
/* Runtime lifecycle                                                         */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_runtime_status
veyra_runtime_initialize(
    veyra_runtime_context** out_context,
    const veyra_runtime_config* config);

VEYRA_RUNTIME_API void
veyra_runtime_shutdown(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API void
veyra_runtime_reset(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API int
veyra_runtime_is_initialized(
    const veyra_runtime_context* context);

/* ========================================================================= */
/* Runtime info                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API const char*
veyra_runtime_get_version_string(void);

VEYRA_RUNTIME_API const char*
veyra_runtime_get_name(void);

VEYRA_RUNTIME_API const char*
veyra_runtime_get_short_name(void);

/* ========================================================================= */
/* Runtime configuration / statistics                                        */
/* ========================================================================= */

VEYRA_RUNTIME_API const veyra_runtime_config*
veyra_runtime_get_config(
    const veyra_runtime_context* context);

VEYRA_RUNTIME_API veyra_runtime_status
veyra_runtime_get_stats(
    const veyra_runtime_context* context,
    veyra_runtime_stats* out_stats);

/* ========================================================================= */
/* Core subsystem access                                                     */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_runtime_heap*
veyra_runtime_get_heap(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API const veyra_runtime_heap*
veyra_runtime_get_heap_const(
    const veyra_runtime_context* context);

VEYRA_RUNTIME_API veyra_extern_registry*
veyra_runtime_get_extern_registry(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API const veyra_extern_registry*
veyra_runtime_get_extern_registry_const(
    const veyra_runtime_context* context);

/* ========================================================================= */
/* Root management                                                           */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_runtime_status
veyra_runtime_add_root(
    veyra_runtime_context* context,
    veyra_runtime_object* object);

VEYRA_RUNTIME_API veyra_runtime_status
veyra_runtime_remove_root(
    veyra_runtime_context* context,
    veyra_runtime_object* object);

VEYRA_RUNTIME_API void
veyra_runtime_clear_roots(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API uint64_t
veyra_runtime_root_count(
    const veyra_runtime_context* context);

/* ========================================================================= */
/* Call frame bookkeeping                                                    */
/* ========================================================================= */

VEYRA_RUNTIME_API void
veyra_runtime_push_call_frame(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API int
veyra_runtime_pop_call_frame(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API uint64_t
veyra_runtime_call_depth(
    const veyra_runtime_context* context);

/* ========================================================================= */
/* GC / collection                                                           */
/* ========================================================================= */

VEYRA_RUNTIME_API uint64_t
veyra_runtime_collect(
    veyra_runtime_context* context);

VEYRA_RUNTIME_API int
veyra_runtime_should_collect(
    const veyra_runtime_context* context);

/* ========================================================================= */
/* Allocation helpers                                                        */
/* ========================================================================= */

VEYRA_RUNTIME_API void*
veyra_runtime_alloc(
    veyra_runtime_context* context,
    size_t size,
    size_t alignment);

VEYRA_RUNTIME_API void
veyra_runtime_free(
    veyra_runtime_context* context,
    void* ptr,
    size_t size,
    size_t alignment);

/* ========================================================================= */
/* ABI helpers                                                               */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_runtime_status
veyra_runtime_validate_call_frame(
    const veyra_runtime_context* context,
    const veyra_abi_call_frame* frame);

VEYRA_RUNTIME_API veyra_runtime_status
veyra_runtime_marshal_call_frame(
    const veyra_runtime_context* context,
    const veyra_abi_call_frame* frame,
    veyra_value* out_values,
    size_t out_capacity,
    size_t* out_count);

/* ========================================================================= */
/* Panic bridge                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API void
veyra_runtime_abort(
    veyra_runtime_context* context,
    const char* message);

/* ========================================================================= */
/* Defaults                                                                  */
/* ========================================================================= */

static inline veyra_runtime_config
veyra_runtime_default_config(void) {
    veyra_runtime_config config;
    config.allocator = 0;
    config.flags =
        (uint32_t)VEYRA_RUNTIME_FLAG_AUTO_COLLECT |
        (uint32_t)VEYRA_RUNTIME_FLAG_AUTO_REGISTER_ROOTS |
        (uint32_t)VEYRA_RUNTIME_FLAG_STRICT_ABI |
        (uint32_t)VEYRA_RUNTIME_FLAG_TRACK_STATS;
    config.reserved_flags = 0;
    config.initial_heap_threshold_bytes = (size_t)(1024u * 1024u);
    config.heap_growth_factor_percent = 200u;
    config.abi_version_major = 0u;
    config.abi_version_minor = 1u;
    config.reserved0 = 0;
    config.reserved1 = 0;
    return config;
}

/* ========================================================================= */
/* Inline helpers                                                            */
/* ========================================================================= */

static inline int
veyra_runtime_status_success(veyra_runtime_status status) {
    return status == VEYRA_RUNTIME_STATUS_OK;
}

static inline int
veyra_runtime_flag_is_set(uint32_t flags, veyra_runtime_flag flag) {
    return (flags & (uint32_t)flag) != 0u;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_RUNTIME_H */