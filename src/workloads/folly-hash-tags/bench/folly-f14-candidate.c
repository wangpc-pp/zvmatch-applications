#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = 12 };

static uint8_t tags[ELEMENTS + 1];
static uint32_t full_keys[ELEMENTS];

static void prepare(void) {
  fill_tags(tags, ELEMENTS);
  for (size_t i = 0; i < ELEMENTS; ++i)
    full_keys[i] = 200 + i;
  tags[1] = tags[7] = tags[10] = 0x5d;
}

static uint64_t run(size_t count) {
  return hash_tag_candidate(tags, full_keys, count, 0x5d, 210);
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    if (tags[i] == 0x5d && full_keys[i] == 210)
      return i;
  return count;
}

const struct benchmark benchmark_folly_f14_candidate = {
    .name = "folly-f14-candidate",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
