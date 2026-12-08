#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = APPLICATION_COUNT, BITMAP_BYTES = (ELEMENTS + 7) / 8 };

static uint8_t input[ELEMENTS];
static uint8_t first[BITMAP_BYTES];
static uint8_t second[BITMAP_BYTES];

static void prepare(void) { fill_json(input, ELEMENTS); }

static uint64_t run(void) {
  kunpeng_string_masks(input, ELEMENTS, first, second);
  return 0;
}

const struct benchmark benchmark_simdjson_kunpeng_strings = {
    .name = "simdjson-kunpeng-strings",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BITMAPS,
    .output.bitmaps = {first, second},
};
