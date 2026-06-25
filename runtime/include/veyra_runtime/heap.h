#ifndef VEYRA_RUNTIME_HEAP_H
#define VEYRA_RUNTIME_HEAP_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/api.h"
#include "veyra_runtime/alloc.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Opaque handles                                                            */
/* ========================================================================= */

typedef struct veyra_runtime_heap veyra_runtime_heap;
typedef struct veyra_runtime_context veyra_runtime_context;
typedef struct veyra_runtime_object veyra_runtime_object;

/* ========================================================================= */
/* Heap status                                                               */
/* ========================================================================= */

typedef enum veyra_heap_status {
    VEYRA_HEAP_STATUS_OK = 0,
    VEYRA_HEAP_STATUS_INVALID_ARGUMENT,
    VEYRA_HEAP_STATUS_INVALID_STATE,
    VEYRA_HEAP_STATUS_OUT_OF_MEMORY,
    VEYRA_HEAP_STATUS_NOT_FOUND
} veyra_heap_status;

/* ========================================================================= */
/* Heap flags                                                                */
/* ========================================================================= */

typedef enum veyra_heap_flag {
    VEYRA_HEAP_FLAG_NONE            = 0,
    VEYRA_HEAP_FLAG_AUTO_COLLECT    = 1u << 0u,
    VEYRA_HEAP_FLAG_ZERO_INITIALIZE = 1u << 1u,
    VEYRA_HEAP_FLAG_TRACK_STATS     = 1u << 2u
} veyra_heap_flag;

/* ========================================================================= */
/* Heap configuration                                                        */
/* ========================================================================= */

typedef struct veyra_heap_config {
    const veyra_allocator* allocator;
    size_t initial_threshold_bytes;
    uint32_t growth_factor_percent;
    uint32_t flags;
    uint64_t reserved0;
    uint64_t reserved1;
} veyra_heap_config;

/* ========================================================================= */
/* Heap statistics                                                           */
/* ========================================================================= */

typedef struct veyra_heap_stats {
    uint64_t object_count;
    uint64_t bytes_allocated;
    uint64_t bytes_peak;
    uint64_t collection_count;
    uint64_t reclaimed_objects;
    uint64_t reclaimed_bytes;
} veyra_heap_stats;

/* ========================================================================= */
/* Heap lifecycle                                                            */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_heap_status
veyra_heap_create(
    veyra_runtime_heap** out_heap,
    const veyra_heap_config* config);

VEYRA_RUNTIME_API void
veyra_heap_destroy(
    veyra_runtime_heap* heap);

VEYRA_RUNTIME_API void
veyra_heap_reset(
    veyra_runtime_heap* heap);

/* ========================================================================= */
/* Heap configuration / owner                                                */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_heap_status
veyra_heap_set_owner_context(
    veyra_runtime_heap* heap,
    veyra_runtime_context* context);

VEYRA_RUNTIME_API veyra_runtime_context*
veyra_heap_get_owner_context(
    veyra_runtime_heap* heap);

VEYRA_RUNTIME_API const veyra_runtime_context*
veyra_heap_get_owner_context_const(
    const veyra_runtime_heap* heap);

VEYRA_RUNTIME_API const veyra_heap_config*
veyra_heap_get_config(
    const veyra_runtime_heap* heap);

VEYRA_RUNTIME_API veyra_heap_status
veyra_heap_get_stats(
    const veyra_runtime_heap* heap,
    veyra_heap_stats* out_stats);

/* ========================================================================= */
/* Raw allocation interface                                                  */
/* ========================================================================= */

VEYRA_RUNTIME_API void*
veyra_heap_alloc(
    veyra_runtime_heap* heap,
    size_t size,
    size_t alignment);

VEYRA_RUNTIME_API void*
veyra_heap_realloc(
    veyra_runtime_heap* heap,
    void* ptr,
    size_t old_size,
    size_t new_size,
    size_t alignment);

VEYRA_RUNTIME_API void
veyra_heap_free(
    veyra_runtime_heap* heap,
    void* ptr,
    size_t size,
    size_t alignment);

/* ========================================================================= */
/* Managed object registration                                               */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_heap_status
veyra_heap_register_object(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object,
    size_t object_size);

VEYRA_RUNTIME_API veyra_heap_status
veyra_heap_unregister_object(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object);

/* ========================================================================= */
/* GC / root operations                                                      */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_heap_status
veyra_heap_mark_object(
    veyra_runtime_heap* heap,
    veyra_runtime_object* object);

VEYRA_RUNTIME_API uint64_t
veyra_heap_collect(
    veyra_runtime_heap* heap);

VEYRA_RUNTIME_API int
veyra_heap_should_collect(
    const veyra_runtime_heap* heap);

VEYRA_RUNTIME_API size_t
veyra_heap_threshold_bytes(
    const veyra_runtime_heap* heap);

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

VEYRA_RUNTIME_API int
veyra_heap_is_valid(
    const veyra_runtime_heap* heap);

static inline int
veyra_heap_status_success(veyra_heap_status status) {
    return status == VEYRA_HEAP_STATUS_OK;
}

static inline int
veyra_heap_flag_is_set(uint32_t flags, veyra_heap_flag flag) {
    return (flags & (uint32_t)flag) != 0u;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_HEAP_H */
