#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint16_t input[ELEMENTS];
static uint16_t output[ELEMENTS];

static void prepare(void) {
  fill_halfwords(input, ELEMENTS, database_keys, database_key_count);
}

static uint64_t run(size_t count) {
  database_u16_membership(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u16(input[i], database_keys, database_key_count);
  return 0;
}

const struct benchmark benchmark_database_in = {
    .name = "database-in",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = HALFWORDS,
    .output.halfwords = output,
};
