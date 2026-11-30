<div align="center">

# bytepool

**A bump allocator in C. O(1) allocation, zero per-allocation headers, one reset for everything.**

[![ci](https://github.com/vetmodev/bytepool/actions/workflows/ci.yml/badge.svg)](https://github.com/vetmodev/bytepool/actions/workflows/ci.yml)
![c](https://img.shields.io/badge/C-C11-00599C?logo=c&logoColor=white)
![deps](https://img.shields.io/badge/dependencies-none-2ea043)
![license](https://img.shields.io/badge/license-MIT-blue)

</div>

---

## What it is

An arena allocator: you reserve one block, carve allocations off the front, and free the whole thing at once. No free list, no metadata per allocation, no fragmentation beyond alignment padding.

It is the right tool for request-scoped work — parse a request, build a response, reset. It is the wrong tool for anything with individual lifetimes, and the README says so instead of pretending otherwise.

```c
#include "arena.h"

arena *a = arena_create(64 * 1024);
void *buf = arena_alloc(a, 4096, 64);      /* 64-byte aligned */
char *s   = arena_calloc(a, 32, 1, 1);     /* zeroed */

arena_reset(a);                             /* everything is free again */
arena_destroy(a);
```

## API

| Function | Contract |
|---|---|
| `arena_create(capacity)` | Returns NULL for zero capacity or allocation failure |
| `arena_alloc(a, size, align)` | Returns NULL on exhaustion, non-power-of-two alignment, or size overflow; a failed allocation does not move the bump pointer |
| `arena_calloc(a, count, size, align)` | `count * size` is checked for overflow before allocating |
| `arena_reset(a)` | Invalidates every pointer handed out |
| `arena_used/capacity/remaining(a)` | Bookkeeping, NULL-safe |

## The details that usually get skipped

- **Overflow-safe arithmetic.** `used + size` is never computed directly; the code asks whether `size` fits in `capacity - start` after proving `start <= capacity`. Both `SIZE_MAX` cases are tested.
- **Alignment is a power of two up to 64 bytes, or it is rejected.** The backing block itself is 64-byte aligned, so a request for 128 bytes of alignment returns NULL instead of a pointer that only looks aligned.
- **A failed allocation is a no-op.** The bump pointer does not advance, so a caller that retries with a smaller size gets the same bytes.
- **Zero is not a valid size.** Returning a pointer for a zero-byte request hides bugs and makes the "different pointer" invariant false.

## Build and test

```bash
make test
```

The suite covers alignment for every power of two up to 512, exhaustion, padding accounting, reset reuse, zeroing, and overflow attempts. CI runs the same tests under `-fsanitize=address,undefined`.

## Limitations

- No individual `free`; that is the point, not an oversight.
- Not thread-safe. One arena per goroutine/thread, or a lock around it.
- A single contiguous block: `capacity` is the hard ceiling.

## License

MIT — see [LICENSE](LICENSE).
