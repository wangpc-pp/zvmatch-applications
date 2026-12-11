#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS, "description of the item ");
  input[ELEMENTS / 2] = '\\';
  input[ELEMENTS - 1] = '"';
}

static uint64_t run(size_t count) {
  return json_find_quote_or_escape(input, count);
}

static uint64_t reference(size_t count) {
  return ref_first_u8(input, count, quote_escape_keys, 2, true);
}

const struct benchmark benchmark_folly_first_of = {
    .name = "folly-first-of",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
