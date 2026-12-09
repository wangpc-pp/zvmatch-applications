#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "name,language,quote\r\nAda,C,\"hello, vectors\"\r\n");
}

static uint64_t run(size_t count) {
  csv_delimiter_mask(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u8(input[i], csv_keys, 4);
  return 0;
}

const struct benchmark benchmark_csv = {
    .name = "csv",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BYTES,
    .output.bytes = output,
};
