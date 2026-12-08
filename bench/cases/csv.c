#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "name,language,quote\r\nAda,C,\"hello, vectors\"\r\n");
}

static uint64_t run(void) {
  csv_delimiter_mask(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_csv = {
    .name = "csv",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
