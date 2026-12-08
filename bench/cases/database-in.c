#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint16_t input[ELEMENTS];
static uint16_t output[ELEMENTS];

static void prepare(void) {
  fill_halfwords(input, ELEMENTS, database_keys, database_key_count);
}

static uint64_t run(void) {
  database_u16_membership(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_database_in = {
    .name = "database-in",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = HALFWORDS,
    .output.halfwords = output,
};
