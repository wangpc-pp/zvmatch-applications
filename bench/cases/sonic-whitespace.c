#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 257 };

static uint8_t input[ELEMENTS];

static void prepare(void) { fill_whitespace(input, ELEMENTS); }

static uint64_t run(void) { return json_skip_whitespace(input, ELEMENTS); }

const struct benchmark benchmark_sonic_whitespace = {
    .name = "sonic-whitespace",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
