#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 65536 };

static uint8_t input[ELEMENTS];
static uint8_t keys[8];

static void prepare(void) { fill_arm_search(input, ELEMENTS, keys, false); }

static uint64_t run(void) { return arm_any_of_u8(input, ELEMENTS, keys); }

const struct benchmark benchmark_arm_any_miss = {
    .name = "arm-any-miss",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
