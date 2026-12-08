#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 128, SECOND_ELEMENTS = 128, HITS = 1 };

static uint16_t first[ELEMENTS];
static uint16_t second[SECOND_ELEMENTS];

static void prepare(void) {
  fill_intersection(first, ELEMENTS, second, SECOND_ELEMENTS, HITS);
}

static uint64_t run(void) {
  return intersect_u16(first, ELEMENTS, second, SECOND_ELEMENTS);
}

const struct benchmark benchmark_simsimd_128x128 = {
    .name = "simsimd-128x128",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
