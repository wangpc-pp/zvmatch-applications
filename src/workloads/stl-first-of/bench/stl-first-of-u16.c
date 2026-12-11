#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = 255, KEY_COUNT = 6, KEY_STORAGE = 8 };

static uint16_t input[ELEMENTS];
static uint16_t keys[KEY_STORAGE];

static void prepare(void) {
  for (size_t i = 0; i < KEY_COUNT; ++i)
    keys[i] = 0x9000 + i;
  for (size_t i = KEY_COUNT; i < KEY_STORAGE; ++i)
    keys[i] = keys[0];
  for (size_t i = 0; i < ELEMENTS; ++i)
    input[i] = i;
  input[ELEMENTS / 2] = keys[KEY_COUNT - 1];
}

static uint64_t run(size_t count) {
  return stl_find_first_u16(input, count, keys, KEY_COUNT);
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    if (contains_u16(input[i], keys, KEY_COUNT))
      return i;
  return count;
}

const struct benchmark benchmark_stl_first_of_u16 = {
    .name = "stl-first-of-u16",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
