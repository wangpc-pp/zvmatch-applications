#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = 1024, SECOND_ELEMENTS = 1024, HITS = 512 };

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

const struct benchmark benchmark_simsimd_1024x1024 = {
    .name = "simsimd-1024x1024",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
