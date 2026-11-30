#ifndef BYTEPOOL_ARENA_H
#define BYTEPOOL_ARENA_H

#include <stddef.h>

/*
 * arena is a bump allocator: allocations are carved off the front of one
 * contiguous block, and the whole block is released at once by reset.
 *
 * It trades the ability to free individual allocations for two properties
 * that matter in hot paths: every allocation is O(1), and there is no
 * per-allocation header, so fragmentation can never exceed the alignment
 * padding.
 */

typedef struct arena arena;

/* arena_create allocates capacity bytes. Returns NULL on failure or if
 * capacity is zero. */
arena *arena_create(size_t capacity);

/* arena_destroy releases the arena. NULL is a no-op. */
void arena_destroy(arena *a);

/* arena_alloc returns size bytes aligned to alignment, or NULL if the arena
 * is exhausted, alignment is not a power of two, alignment exceeds 64, or the
 * size arithmetic would overflow. A successful allocation is never smaller
 * than requested. */
void *arena_alloc(arena *a, size_t size, size_t alignment);

/* arena_calloc is arena_alloc followed by memset(0). count * size is checked
 * for overflow. */
void *arena_calloc(arena *a, size_t count, size_t size, size_t alignment);

/* arena_reset makes every byte available again. Pointers handed out before
 * the reset are invalid afterwards. */
void arena_reset(arena *a);

size_t arena_used(const arena *a);
size_t arena_capacity(const arena *a);
size_t arena_remaining(const arena *a);

#endif /* BYTEPOOL_ARENA_H */
