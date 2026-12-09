#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint8_t input[ELEMENTS];
static uint8_t output[ELEMENTS];

static void prepare(void) {
  repeat_text(input, ELEMENTS,
              "向量扩展可以同时比较多个字节。标点符号会影响分词的边界。\n");
}

static uint64_t run(size_t count) {
  tokenizer_split_bytes(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u8(input[i], tokenizer_split_keys, 8);
  return 0;
}

const struct benchmark benchmark_tokenizer_split_chinese = {
    .name = "tokenizer-split-chinese",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = BYTES,
    .output.bytes = output,
};
