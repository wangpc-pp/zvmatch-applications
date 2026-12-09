#include "bench.h"
#include "fixture.h"
#include "workloads.h"

enum { ELEMENTS = 16 };

static uint8_t tags[ELEMENTS + 1];

static void prepare(void) { fill_tags(tags, ELEMENTS); }

static uint64_t run(size_t count) { return hash_tag_first(tags, count, 0x5d); }

static uint64_t reference(size_t count) {
  static const uint8_t tag[1] = {0x5d};
  return ref_first_u8(tags, count, tag, 1, true);
}

const struct benchmark benchmark_folly_chm_tag_miss = {
    .name = "folly-chm-tag-miss",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
};
