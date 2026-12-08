#include "applications.h"
#include "bench.h"
#include "fixtures.h"

enum { ELEMENTS = APPLICATION_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "分词示例: \"Vector matching\", 语言标签 zh-CN。\n");
}

static uint64_t run(void) {
  tokenizer_split_bytes(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_tokenizer_split_mixed = {
    .name = "tokenizer-split-mixed",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = BYTES,
    .output.bytes = output,
};
