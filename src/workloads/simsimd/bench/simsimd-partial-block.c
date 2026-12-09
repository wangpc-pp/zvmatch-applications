#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = 129, SECOND_ELEMENTS = 1025, HITS = 17 };

static uint16_t first[ELEMENTS];
static uint16_t second[SECOND_ELEMENTS];

static void prepare(void) {
  fill_intersection(first, ELEMENTS, second, SECOND_ELEMENTS, HITS);
}

static uint64_t run(size_t count) {
  return intersect_u16(first, count, second, SECOND_ELEMENTS);
}

static uint64_t reference(size_t count) {
  return ref_intersection(first, count, second, SECOND_ELEMENTS);
}

const struct benchmark benchmark_simsimd_partial_block = {
    .name = "simsimd-partial-block",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
