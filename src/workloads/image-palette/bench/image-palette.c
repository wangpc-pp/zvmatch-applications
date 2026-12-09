#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  uint32_t random = UINT32_C(0xc001d00d);
  for (size_t i = 0; i < ELEMENTS; ++i)
    input[i] = next_random(&random);
}

static uint64_t run(size_t count) {
  image_palette_membership(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u8(input[i], palette_keys, palette_key_count);
  return 0;
}

const struct benchmark benchmark_image_palette = {
    .name = "image-palette",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BYTES,
    .output.bytes = output,
};
