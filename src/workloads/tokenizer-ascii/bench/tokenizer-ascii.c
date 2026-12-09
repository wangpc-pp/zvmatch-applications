#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "Hey, friend!\tHow are you? \"Small sets\" work here.\n");
}

static uint64_t run(size_t count) {
  tokenizer_bert_ascii_boundaries(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    output[i] =
        contains_u8(input[i], tokenizer_ascii_keys, tokenizer_ascii_key_count);
  return 0;
}

const struct benchmark benchmark_tokenizer_ascii = {
    .name = "tokenizer-ascii",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BYTES,
    .output.bytes = output,
};
