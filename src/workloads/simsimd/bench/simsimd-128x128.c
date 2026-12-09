#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = 128, SECOND_ELEMENTS = 128, HITS = 1 };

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

const struct benchmark benchmark_simsimd_128x128 = {
    .name = "simsimd-128x128",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
