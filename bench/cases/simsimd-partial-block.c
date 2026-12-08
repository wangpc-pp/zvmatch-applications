#include "bench.h"
#include "fixtures.h"
#include "workloads.h"

enum { ELEMENTS = 129, SECOND_ELEMENTS = 1025, HITS = 17 };

static uint16_t first[ELEMENTS];
static uint16_t second[SECOND_ELEMENTS];

static void prepare(void) {
  fill_intersection(first, ELEMENTS, second, SECOND_ELEMENTS, HITS);
}

static uint64_t run(void) {
  return intersect_u16(first, ELEMENTS, second, SECOND_ELEMENTS);
}

const struct benchmark benchmark_simsimd_partial_block = {
    .name = "simsimd-partial-block",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
};
