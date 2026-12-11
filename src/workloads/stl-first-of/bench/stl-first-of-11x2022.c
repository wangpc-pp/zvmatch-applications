#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = 2022, KEY_COUNT = 11, KEY_STORAGE = 16 };

static uint8_t input[ELEMENTS];
static uint8_t keys[KEY_STORAGE];

static void prepare(void) { fill_stl_bytes(input, ELEMENTS, keys, KEY_COUNT); }

static uint64_t run(size_t count) {
  return stl_find_first_u8(input, count, keys, KEY_COUNT);
}

static uint64_t reference(size_t count) {
  return ref_first_u8(input, count, keys, KEY_COUNT, true);
}

const struct benchmark benchmark_stl_first_of_11x2022 = {
    .name = "stl-first-of-11x2022",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
