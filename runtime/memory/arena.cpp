/*
 * Veyra Runtime - Arena Allocator
 */

#include "veyra_runtime/alloc.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Arena data structures                                                     */
/* ========================================================================= */

struct veyra_arena_block {
    struct veyra_arena_block* next;
    size_t capacity;
    size_t used;
    unsigned char data[1];
};

struct veyra_arena {
    const veyra_allocator* allocator;
    struct veyra_arena_block* head;
    struct veyra_arena_block* tail;
    size_t block_size;
    size_t total_reserved;
    size_t total_used;
};

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static size_t veyra_arena_max_size(size_t a, size_t b) {
    return a > b ? a : b;
}

static size_t veyra_arena_align_up(size_t value, size_t alignment) {
    return veyra_align_forward(value, alignment);
}

static size_t veyra_arena_block_header_size(void) {
    return offsetof(struct veyra_arena_block, data);
}

static struct veyra_arena_block*
veyra_arena_new_block(
    const veyra_allocator* allocator,
    size_t capacity) {
    const size_t header_size = veyra_arena_block_header_size();
    const size_t total_size = header_size + capacity;

    struct veyra_arena_block* block =
        (struct veyra_arena_block*)veyra_alloc(
            allocator,
            total_size,
            alignof(struct veyra_arena_block));

    if (block == NULL) {
        return NULL;
    }

    block->next = NULL;
    block->capacity = capacity;
    block->used = 0;

    return block;
}

static int
veyra_arena_append_block(
    struct veyra_arena* arena,
    size_t minimum_capacity) {
    if (arena == NULL) {
        return 0;
    }

    const size_t desired =
        veyra_arena_max_size(arena->block_size, minimum_capacity);

    struct veyra_arena_block* block =
        veyra_arena_new_block(arena->allocator, desired);

    if (block == NULL) {
        return 0;
    }

    if (arena->tail != NULL) {
        arena->tail->next = block;
    } else {
        arena->head = block;
    }

    arena->tail = block;
    arena->total_reserved += desired;
    return 1;
}

/* ========================================================================= */
/* Public arena API                                                          */
/* ========================================================================= */

extern "C" struct veyra_arena*
veyra_arena_create(
    const veyra_allocator* allocator,
    size_t block_size) {
    if (allocator == NULL) {
        allocator = veyra_default_allocator();
    }

    if (block_size == 0) {
        block_size = 4096;
    }

    struct veyra_arena* arena =
        (struct veyra_arena*)veyra_alloc(
            allocator,
            sizeof(struct veyra_arena),
            alignof(struct veyra_arena));

    if (arena == NULL) {
        return NULL;
    }

    arena->allocator = allocator;
    arena->head = NULL;
    arena->tail = NULL;
    arena->block_size = block_size;
    arena->total_reserved = 0;
    arena->total_used = 0;

    return arena;
}

extern "C" void
veyra_arena_destroy(
    struct veyra_arena* arena) {
    if (arena == NULL) {
        return;
    }

    struct veyra_arena_block* block = arena->head;
    while (block != NULL) {
        struct veyra_arena_block* next = block->next;
        const size_t total_size =
            veyra_arena_block_header_size() + block->capacity;

        veyra_free(
            arena->allocator,
            block,
            total_size,
            alignof(struct veyra_arena_block));

        block = next;
    }

    veyra_free(
        arena->allocator,
        arena,
        sizeof(struct veyra_arena),
        alignof(struct veyra_arena));
}

extern "C" void
veyra_arena_reset(
    struct veyra_arena* arena) {
    if (arena == NULL) {
        return;
    }

    struct veyra_arena_block* block = arena->head;
    while (block != NULL) {
        block->used = 0;
        block = block->next;
    }

    arena->tail = arena->head;
    while (arena->tail != NULL && arena->tail->next != NULL) {
        arena->tail = arena->tail->next;
    }

    arena->total_used = 0;
}

extern "C" void*
veyra_arena_alloc(
    struct veyra_arena* arena,
    size_t size,
    size_t alignment) {
    if (arena == NULL || size == 0) {
        return NULL;
    }

    if (!veyra_is_power_of_two(alignment)) {
        alignment = alignof(void*);
    }

    if (arena->tail == NULL) {
        if (!veyra_arena_append_block(arena, size + alignment)) {
            return NULL;
        }
    }

    for (;;) {
        struct veyra_arena_block* block = arena->tail;
        const size_t aligned_used =
            veyra_arena_align_up(block->used, alignment);

        if (aligned_used + size <= block->capacity) {
            void* ptr = (void*)(block->data + aligned_used);
            block->used = aligned_used + size;
            arena->total_used += size;
            return ptr;
        }

        if (!veyra_arena_append_block(arena, size + alignment)) {
            return NULL;
        }
    }
}

extern "C" void*
veyra_arena_alloc_zeroed(
    struct veyra_arena* arena,
    size_t size,
    size_t alignment) {
    void* ptr = veyra_arena_alloc(arena, size, alignment);
    if (ptr != NULL) {
        memset(ptr, 0, size);
    }
    return ptr;
}

extern "C" char*
veyra_arena_strdup(
    struct veyra_arena* arena,
    const char* text) {
    if (arena == NULL || text == NULL) {
        return NULL;
    }

    size_t len = 0;
    while (text[len] != '\0') {
        ++len;
    }

    char* out = (char*)veyra_arena_alloc(arena, len + 1, alignof(char));
    if (out == NULL) {
        return NULL;
    }

    memcpy(out, text, len);
    out[len] = '\0';
    return out;
}

extern "C" const veyra_allocator*
veyra_arena_allocator(
    const struct veyra_arena* arena) {
    return arena != NULL ? arena->allocator : veyra_default_allocator();
}

extern "C" size_t
veyra_arena_block_size(
    const struct veyra_arena* arena) {
    return arena != NULL ? arena->block_size : 0;
}

extern "C" size_t
veyra_arena_total_reserved(
    const struct veyra_arena* arena) {
    return arena != NULL ? arena->total_reserved : 0;
}

extern "C" size_t
veyra_arena_total_used(
    const struct veyra_arena* arena) {
    return arena != NULL ? arena->total_used : 0;
}

extern "C" int
veyra_arena_is_valid(
    const struct veyra_arena* arena) {
    return arena != NULL && arena->allocator != NULL;
}