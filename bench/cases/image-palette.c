#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  uint32_t random = UINT32_C(0xc001d00d);
  for (size_t i = 0; i < ELEMENTS; ++i)
    input[i] = next_random(&random);
}

static uint64_t run(void) {
  image_palette_membership(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_image_palette = {
    .name = "image-palette",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
