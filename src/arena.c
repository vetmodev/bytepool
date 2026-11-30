#include "arena.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The block itself must be at least as aligned as anything we hand out. */
#define ARENA_ALIGN 64

struct arena {
    unsigned char *base;
    size_t capacity;
    size_t used;
};

static int is_power_of_two(size_t v)
{
    return v != 0 && (v & (v - 1)) == 0;
}

static int align_up(size_t value, size_t alignment, size_t *out)
{
    size_t mask;

    if (!is_power_of_two(alignment)) {
        return 0;
    }
    mask = alignment - 1;
    if (value > SIZE_MAX - mask) {
        return 0;
    }
    *out = (value + mask) & ~mask;
    return 1;
}

arena *arena_create(size_t capacity)
{
    arena *a;
    size_t storage;

    if (capacity == 0) {
        return NULL;
    }
    /* aligned_alloc requires the size to be a multiple of the alignment. */
    if (capacity > SIZE_MAX - (ARENA_ALIGN - 1)) {
        return NULL;
    }
    storage = (capacity + (ARENA_ALIGN - 1)) & ~(size_t)(ARENA_ALIGN - 1);

    a = (arena *)malloc(sizeof(*a));
    if (a == NULL) {
        return NULL;
    }
    a->base = (unsigned char *)aligned_alloc(ARENA_ALIGN, storage);
    if (a->base == NULL) {
        free(a);
        return NULL;
    }
    a->capacity = capacity;
    a->used = 0;
    return a;
}

void arena_destroy(arena *a)
{
    if (a == NULL) {
        return;
    }
    free(a->base);
    free(a);
}

void *arena_alloc(arena *a, size_t size, size_t alignment)
{
    size_t start;

    if (a == NULL || size == 0) {
        return NULL;
    }
    /* Hard ceiling: an allocation cannot be aligned more strictly than the
     * block backing it. Reject instead of returning a misaligned pointer. */
    if (alignment > ARENA_ALIGN) {
        return NULL;
    }
    if (!align_up(a->used, alignment, &start)) {
        return NULL;
    }
    /* start >= used because align_up only moves forward; the subtraction is
     * the only overflow-safe way to ask "does size fit in what remains". */
    if (start > a->capacity || size > a->capacity - start) {
        return NULL;
    }
    a->used = start + size;
    return a->base + start;
}

void *arena_calloc(arena *a, size_t count, size_t size, size_t alignment)
{
    void *p;

    if (count != 0 && size > SIZE_MAX / count) {
        return NULL;
    }
    p = arena_alloc(a, count * size, alignment);
    if (p != NULL) {
        memset(p, 0, count * size);
    }
    return p;
}

void arena_reset(arena *a)
{
    if (a != NULL) {
        a->used = 0;
    }
}

size_t arena_used(const arena *a)
{
    return a == NULL ? 0 : a->used;
}

size_t arena_capacity(const arena *a)
{
    return a == NULL ? 0 : a->capacity;
}

size_t arena_remaining(const arena *a)
{
    return a == NULL ? 0 : a->capacity - a->used;
}
