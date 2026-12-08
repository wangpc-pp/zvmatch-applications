#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 129 };

static uint8_t input[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS, "description of the item ");
  input[ELEMENTS / 2] = '\\';
  input[ELEMENTS - 1] = '"';
}

static uint64_t run(void) { return json_find_quote_or_escape(input, ELEMENTS); }

const struct benchmark benchmark_folly_first_of = {
    .name = "folly-first-of",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
