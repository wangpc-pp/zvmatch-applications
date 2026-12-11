#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];

static void prepare(void) { fill_whitespace(input, ELEMENTS); }

static uint64_t run(size_t count) { return json_skip_whitespace(input, count); }

static uint64_t reference(size_t count) {
  return ref_first_u8(input, count, whitespace_scan_keys, 4, false);
}

const struct benchmark benchmark_folly_first_not_of = {
    .name = "folly-first-not-of",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
