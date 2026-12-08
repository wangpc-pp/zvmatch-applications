#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 129 };

static uint8_t input[ELEMENTS];

static void prepare(void) { fill_whitespace(input, ELEMENTS); }

static uint64_t run(void) { return json_skip_whitespace(input, ELEMENTS); }

const struct benchmark benchmark_folly_first_not_of = {
    .name = "folly-first-not-of",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
