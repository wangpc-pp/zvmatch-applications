#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = 1024 * 1024, BITMAP_BYTES = (ELEMENTS + 7) / 8 };

static uint8_t input[ELEMENTS];
static uint8_t first[BITMAP_BYTES];
static uint8_t second[BITMAP_BYTES];

static void prepare(void) {
  uint32_t random = UINT32_C(0x725ad95f);
  for (size_t i = 0; i < ELEMENTS; ++i)
    input[i] = 1 + next_random(&random) % 127;
}

static uint64_t run(size_t count) {
  lemire_classifier(input, count, first, second);
  return 0;
}

static uint64_t reference(size_t count) {
  ref_bitmaps(input, count, first, second, structural_keys, 6, whitespace_keys,
              4);
  return 0;
}

const struct benchmark benchmark_lemire_classifier = {
    .name = "lemire-classifier",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BITMAPS,
    .output.bitmaps = {first, second},
};
