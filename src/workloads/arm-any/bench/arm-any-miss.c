#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = 65536 };

static uint8_t input[ELEMENTS];
static uint8_t keys[16];

static void prepare(void) { fill_arm_search(input, ELEMENTS, keys, false); }

static uint64_t run(size_t count) { return arm_any_of_u8(input, count, keys); }

static uint64_t reference(size_t count) {
  return ref_first_u8(input, count, keys, 8, true) != count;
}

const struct benchmark benchmark_arm_any_miss = {
    .name = "arm-any-miss",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
