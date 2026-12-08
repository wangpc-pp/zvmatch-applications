#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 128, SECOND_ELEMENTS = 1024, HITS = 6 };

static uint16_t first[ELEMENTS];
static uint16_t second[SECOND_ELEMENTS];

static void prepare(void) {
  fill_intersection(first, ELEMENTS, second, SECOND_ELEMENTS, HITS);
}

static uint64_t run(void) {
  return intersect_u16(first, ELEMENTS, second, SECOND_ELEMENTS);
}

const struct benchmark benchmark_simsimd_128x1024 = {
    .name = "simsimd-128x1024",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
