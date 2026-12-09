#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT, BITMAP_BYTES = (ELEMENTS + 7) / 8 };

static uint8_t input[ELEMENTS];
static uint8_t first[BITMAP_BYTES];
static uint8_t second[BITMAP_BYTES];

static void prepare(void) { fill_json(input, ELEMENTS); }

static uint64_t run(size_t count) {
  kunpeng_string_masks(input, count, first, second);
  return 0;
}

static uint64_t reference(size_t count) {
  ref_bitmaps(input, count, first, second, quote_escape_keys, 1,
              quote_escape_keys + 1, 1);
  return 0;
}

const struct benchmark benchmark_simdjson_kunpeng_strings = {
    .name = "simdjson-kunpeng-strings",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BITMAPS,
    .output.bitmaps = {first, second},
};
