#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 14 };

static uint8_t tags[ELEMENTS + 1];

static void prepare(void) { fill_tags(tags, ELEMENTS); }

static uint64_t run(void) { return hash_tag_first(tags, ELEMENTS, 0x5d); }

const struct benchmark benchmark_folly_f14_tag_miss = {
    .name = "folly-f14-tag-miss",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
