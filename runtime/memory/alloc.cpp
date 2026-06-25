/*
 * Veyra Runtime - Allocator Implementation
 */

#include "veyra_runtime/alloc.h"

#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
#include <malloc.h>
#endif

/* ========================================================================= */
/* Platform aligned allocation                                               */
/* ========================================================================= */

static size_t veyra_platform_normalize_alignment(size_t alignment) {
    if (!veyra_is_power_of_two(alignment) || alignment < alignof(void*)) {
        return alignof(void*);
    }
    return alignment;
}

static void* veyra_platform_alloc(size_t size, size_t alignment) {
#if defined(_WIN32)
    alignment = veyra_platform_normalize_alignment(alignment);
    return _aligned_malloc(size, alignment);
#else
    if (alignment <= alignof(void*)) {
        return std::malloc(size);
    }

    void* ptr = nullptr;
    if (posix_memalign(&ptr, alignment, size) != 0) {
        return nullptr;
    }
    return ptr;
#endif
}

static void veyra_platform_free(void* ptr) {
#if defined(_WIN32)
    _aligned_free(ptr);
#else
    std::free(ptr);
#endif
}

/* ========================================================================= */
/* Default allocator functions                                               */
/* ========================================================================= */

static void* veyra_default_alloc_fn(
    void* user_data,
    size_t size,
    size_t alignment) {

    (void)user_data;

    if (size == 0) {
        return nullptr;
    }

    return veyra_platform_alloc(size, alignment);
}

static void* veyra_default_realloc_fn(
    void* user_data,
    void* ptr,
    size_t old_size,
    size_t new_size,
    size_t alignment) {

    (void)user_data;
    (void)old_size;

    if (ptr == nullptr) {
        return veyra_platform_alloc(new_size, alignment);
    }

    if (new_size == 0) {
        veyra_platform_free(ptr);
        return nullptr;
    }

    /* Fallback: allocate new + copy */
    void* new_ptr = veyra_platform_alloc(new_size, alignment);
    if (!new_ptr) {
        return nullptr;
    }

    const size_t copy_size = (old_size < new_size) ? old_size : new_size;
    std::memcpy(new_ptr, ptr, copy_size);

    veyra_platform_free(ptr);
    return new_ptr;
}

static void veyra_default_free_fn(
    void* user_data,
    void* ptr,
    size_t size,
    size_t alignment) {

    (void)user_data;
    (void)size;
    (void)alignment;

    if (ptr != nullptr) {
        veyra_platform_free(ptr);
    }
}

/* ========================================================================= */
/* Default allocator instance                                                */
/* ========================================================================= */

static const veyra_allocator g_default_allocator = {
    veyra_default_alloc_fn,
    veyra_default_realloc_fn,
    veyra_default_free_fn,
    nullptr
};

const veyra_allocator*
veyra_default_allocator(void) {
    return &g_default_allocator;
}

/* ========================================================================= */
/* Public API                                                                */
/* ========================================================================= */

void*
veyra_alloc(
    const veyra_allocator* allocator,
    size_t size,
    size_t alignment) {

    if (!allocator || !allocator->alloc) {
        allocator = veyra_default_allocator();
    }

    if (!veyra_is_power_of_two(alignment)) {
        alignment = alignof(void*);
    }

    return allocator->alloc(allocator->user_data, size, alignment);
}

void*
veyra_realloc(
    const veyra_allocator* allocator,
    void* ptr,
    size_t old_size,
    size_t new_size,
    size_t alignment) {

    if (!allocator || !allocator->realloc) {
        allocator = veyra_default_allocator();
    }

    if (!veyra_is_power_of_two(alignment)) {
        alignment = alignof(void*);
    }

    return allocator->realloc(
        allocator->user_data,
        ptr,
        old_size,
        new_size,
        alignment);
}

void
veyra_free(
    const veyra_allocator* allocator,
    void* ptr,
    size_t size,
    size_t alignment) {

    if (!allocator || !allocator->free) {
        allocator = veyra_default_allocator();
    }

    allocator->free(allocator->user_data, ptr, size, alignment);
}

/* ========================================================================= */
/* Alignment utilities                                                       */
/* ========================================================================= */

size_t
veyra_align_forward(size_t ptr, size_t alignment) {
    const size_t mask = alignment - 1;
    return (ptr + mask) & ~mask;
}

size_t
veyra_align_backward(size_t ptr, size_t alignment) {
    const size_t mask = alignment - 1;
    return ptr & ~mask;
}

int
veyra_is_power_of_two(size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}
