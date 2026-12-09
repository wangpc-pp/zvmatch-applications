#include "../keys.h"
#include "bench.h"
#include "workloads.h"

enum { ELEMENTS = STANDARD_COUNT };

static uint16_t input[ELEMENTS];
static uint16_t output[ELEMENTS];

static void prepare(void) {
  static const uint16_t sample[] = {
      'H', 'i', ' ',    0x4e16, 0x754c, 0x3000, 'R',
      'V', 'V', 0x2028, 0x00a0, 0x201c, 'Z',    'v',
      'm', 'a', 't',    'c',    'h',    0x201d, '\n',
  };
  for (size_t i = 0; i < ELEMENTS; ++i)
    input[i] = sample[i % (sizeof(sample) / sizeof(sample[0]))];
}

static uint64_t run(size_t count) {
  tokenizer_unicode_whitespace(input, output, count);
  return 0;
}

static uint64_t reference(size_t count) {
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u16(input[i], tokenizer_whitespace_keys,
                             tokenizer_whitespace_key_count);
  return 0;
}

const struct benchmark benchmark_tokenizer_unicode = {
    .name = "tokenizer-unicode",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .reference = reference,
    .output_kind = HALFWORDS,
    .output.halfwords = output,
};
