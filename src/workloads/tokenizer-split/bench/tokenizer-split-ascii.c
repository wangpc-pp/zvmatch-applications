#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "The report says:\r\n\t\"A small set can match several bytes,\" "
              "with spaces, quotes and escapes (\\).\n");
}

static uint64_t run(void) {
  tokenizer_split_bytes(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_tokenizer_split_ascii = {
    .name = "tokenizer-split-ascii",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
