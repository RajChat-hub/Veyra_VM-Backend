#ifndef VEYRA_RUNTIME_ALLOC_H
#define VEYRA_RUNTIME_ALLOC_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra_runtime/api.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Allocator function types                                                  */
/* ========================================================================= */

typedef void* (*veyra_alloc_fn)(
    void* user_data,
    size_t size,
    size_t alignment);

typedef void* (*veyra_realloc_fn)(
    void* user_data,
    void* ptr,
    size_t old_size,
    size_t new_size,
    size_t alignment);

typedef void (*veyra_free_fn)(
    void* user_data,
    void* ptr,
    size_t size,
    size_t alignment);

/* ========================================================================= */
/* Allocator structure                                                       */
/* ========================================================================= */

typedef struct veyra_allocator {
    veyra_alloc_fn   alloc;
    veyra_realloc_fn realloc;
    veyra_free_fn    free;
    void*            user_data;
} veyra_allocator;

/* ========================================================================= */
/* Default allocator                                                         */
/* ========================================================================= */

VEYRA_RUNTIME_API const veyra_allocator*
veyra_default_allocator(void);

/* ========================================================================= */
/* Utility helpers                                                           */
/* ========================================================================= */

VEYRA_RUNTIME_API void*
veyra_alloc(
    const veyra_allocator* allocator,
    size_t size,
    size_t alignment);

VEYRA_RUNTIME_API void*
veyra_realloc(
    const veyra_allocator* allocator,
    void* ptr,
    size_t old_size,
    size_t new_size,
    size_t alignment);

VEYRA_RUNTIME_API void
veyra_free(
    const veyra_allocator* allocator,
    void* ptr,
    size_t size,
    size_t alignment);

/* ========================================================================= */
/* Alignment utilities                                                       */
/* ========================================================================= */

VEYRA_RUNTIME_API size_t
veyra_align_forward(
    size_t ptr,
    size_t alignment);

VEYRA_RUNTIME_API size_t
veyra_align_backward(
    size_t ptr,
    size_t alignment);

VEYRA_RUNTIME_API int
veyra_is_power_of_two(size_t value);

/* ========================================================================= */
/* Allocation helpers                                                        */
/* ========================================================================= */

static inline void*
veyra_alloc_typed(
    const veyra_allocator* allocator,
    size_t element_size,
    size_t count,
    size_t alignment) {

    return veyra_alloc(
        allocator,
        element_size * count,
        alignment);
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_ALLOC_H */
