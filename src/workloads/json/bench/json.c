#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) { fill_json(input, ELEMENTS); }

static uint64_t run(void) {
  json_classify(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_json = {
    .name = "json",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
