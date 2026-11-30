#include "arena.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

static void test_create(void)
{
    CHECK(arena_create(0) == NULL);

    arena *a = arena_create(1024);
    CHECK(a != NULL);
    CHECK(arena_capacity(a) == 1024);
    CHECK(arena_used(a) == 0);
    CHECK(arena_remaining(a) == 1024);
    arena_destroy(a);

    arena_destroy(NULL);
}

static void test_alignment(void)
{
    arena *a = arena_create(4096);
    CHECK(a != NULL);

    for (size_t alignment = 1; alignment <= 64; alignment *= 2) {
        void *p = arena_alloc(a, 7, alignment);
        CHECK(p != NULL);
        CHECK(((uintptr_t)p % alignment) == 0);
    }
    /* The block is aligned to 64 bytes, so anything stricter is refused
     * rather than silently handed out misaligned. */
    CHECK(arena_alloc(a, 7, 128) == NULL);
    arena_destroy(a);
}

static void test_allocates_forward(void)
{
    arena *a = arena_create(256);
    CHECK(a != NULL);

    unsigned char *first = arena_alloc(a, 16, 8);
    unsigned char *second = arena_alloc(a, 16, 8);
    CHECK(first != NULL);
    CHECK(second != NULL);
    CHECK(second > first);
    CHECK((size_t)(second - first) >= 16);
    CHECK(arena_used(a) >= 32);
    CHECK(arena_used(a) <= arena_capacity(a));
    arena_destroy(a);
}

static void test_exhaustion(void)
{
    arena *a = arena_create(64);
    CHECK(a != NULL);

    void *p = arena_alloc(a, 64, 1);
    CHECK(p != NULL);
    CHECK(arena_remaining(a) == 0);

    size_t before = arena_used(a);
    CHECK(arena_alloc(a, 1, 1) == NULL);
    CHECK(arena_used(a) == before);

    arena_destroy(a);
}

static void test_alignment_padding_consumes_space(void)
{
    arena *a = arena_create(64);
    CHECK(a != NULL);

    CHECK(arena_alloc(a, 1, 1) != NULL);
    CHECK(arena_used(a) == 1);

    void *p = arena_alloc(a, 1, 16);
    CHECK(p != NULL);
    CHECK(((uintptr_t)p % 16) == 0);
    CHECK(arena_used(a) == 17);
    arena_destroy(a);
}

static void test_bad_alignment(void)
{
    arena *a = arena_create(64);
    CHECK(a != NULL);

    CHECK(arena_alloc(a, 8, 0) == NULL);
    CHECK(arena_alloc(a, 8, 3) == NULL);
    CHECK(arena_alloc(a, 8, 6) == NULL);
    CHECK(arena_used(a) == 0);
    arena_destroy(a);
}

static void test_zero_size(void)
{
    arena *a = arena_create(64);
    CHECK(a != NULL);
    CHECK(arena_alloc(a, 0, 8) == NULL);
    CHECK(arena_used(a) == 0);
    arena_destroy(a);
}

static void test_reset_reuses_storage(void)
{
    arena *a = arena_create(128);
    CHECK(a != NULL);

    void *p = arena_alloc(a, 128, 1);
    CHECK(p != NULL);
    CHECK(arena_alloc(a, 1, 1) == NULL);

    arena_reset(a);
    CHECK(arena_used(a) == 0);
    CHECK(arena_remaining(a) == 128);

    void *q = arena_alloc(a, 128, 1);
    CHECK(q == p);
    arena_destroy(a);
}

static void test_calloc_zeroes(void)
{
    arena *a = arena_create(128);
    CHECK(a != NULL);

    unsigned char *p = arena_calloc(a, 16, 4, 8);
    CHECK(p != NULL);
    for (size_t i = 0; i < 64; i++) {
        CHECK(p[i] == 0);
    }
    arena_destroy(a);
}

static void test_calloc_overflow(void)
{
    arena *a = arena_create(1024);
    CHECK(a != NULL);

    CHECK(arena_calloc(a, SIZE_MAX / 2, 4, 8) == NULL);
    CHECK(arena_used(a) == 0);
    arena_destroy(a);
}

static void test_size_overflow(void)
{
    arena *a = arena_create(1024);
    CHECK(a != NULL);

    CHECK(arena_alloc(a, SIZE_MAX, 1) == NULL);
    CHECK(arena_alloc(a, SIZE_MAX - 8, 16) == NULL);
    CHECK(arena_used(a) == 0);
    arena_destroy(a);
}

static void test_null_arena(void)
{
    CHECK(arena_alloc(NULL, 1, 1) == NULL);
    CHECK(arena_calloc(NULL, 1, 1, 1) == NULL);
    CHECK(arena_used(NULL) == 0);
    CHECK(arena_capacity(NULL) == 0);
    CHECK(arena_remaining(NULL) == 0);
    arena_reset(NULL);
}

int main(void)
{
    test_create();
    test_alignment();
    test_allocates_forward();
    test_exhaustion();
    test_alignment_padding_consumes_space();
    test_bad_alignment();
    test_zero_size();
    test_reset_reuses_storage();
    test_calloc_zeroes();
    test_calloc_overflow();
    test_size_overflow();
    test_null_arena();

    if (failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("ok\n");
    return EXIT_SUCCESS;
}
