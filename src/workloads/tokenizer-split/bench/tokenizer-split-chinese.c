#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "向量扩展可以同时比较多个字节。标点符号会影响分词的边界。\n");
}

static uint64_t run(void) {
  tokenizer_split_bytes(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_tokenizer_split_chinese = {
    .name = "tokenizer-split-chinese",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
