#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "Hey, friend!\tHow are you? \"Small sets\" work here.\n");
}

static uint64_t run(void) {
  tokenizer_bert_ascii_boundaries(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_tokenizer_ascii = {
    .name = "tokenizer-ascii",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
