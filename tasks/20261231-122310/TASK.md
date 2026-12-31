# serve: replace memory.h with nob temp storage

- STATUS: OPEN
- PRIORITY: 100
- TAGS: serve

`src/memory.h` is the arena allocator copied from tsoding/skedudle
(MIT, but its copyright notice was not carried over). `serve()` mallocs
a 1 MiB `Memory` block per server and resets `.size = 0` after every
request, yet nothing allocates from it: `handle_request` keeps its
request buffer on the stack and never reads its `memory` parameter.

nob.h already ships the same idea, and the rest of tatr uses it:
`temp_alloc`, `temp_sprintf`, `temp_strdup` cut pieces out of one
static buffer (`NOB_TEMP_CAPACITY`, 8 MiB), and `temp_reset()` frees
all of it at once.

Why it matters once a route calls `load_tasks()` per request:
`read_entire_dir` copies every directory name into temp storage
(`temp_strdup`), and `load_tasks` only rewinds to the point after that.
Without a `temp_reset()` per request the temp storage grows with every
request and eventually overflows (`NOB_TEMP_CAPACITY`). Resetting
`Memory.size` does not help: it is a different arena. (The tasks
themselves live on the heap, not in temp storage; see 20261231-122458.)

Plan:

- delete `src/memory.h`, the `Memory request_memory` block and the
  `memory` parameter of `handle_request`
- call `temp_reset()` after each request instead of `.size = 0`
- this also drops `MEMORY_CAPACITY` (missing parentheses) and the
  duplicate `KILO` define
