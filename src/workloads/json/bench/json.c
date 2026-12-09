#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) { fill_json(input, ELEMENTS); }

static uint64_t run(size_t count) {
  json_classify(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i) {
    uint8_t value = input[i];
    output[i] =
        (contains_u8(value, json_structural_keys, 6) ? JSON_CLASS_STRUCTURAL
                                                     : 0) |
        (contains_u8(value, json_whitespace_keys, 4) ? JSON_CLASS_WHITESPACE
                                                     : 0) |
        (contains_u8(value, json_quote_escape_keys, 2)
             ? JSON_CLASS_QUOTE_OR_ESCAPE
             : 0);
  }
  return 0;
}

const struct benchmark benchmark_json = {
    .name = "json",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BYTES,
    .output.bytes = output,
};
