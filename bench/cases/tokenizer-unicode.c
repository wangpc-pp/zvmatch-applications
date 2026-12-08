#include "applications.h"
#include "bench.h"

enum { ELEMENTS = APPLICATION_COUNT };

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

static uint64_t run(void) {
  tokenizer_unicode_whitespace(input, output, ELEMENTS);
  return 0;
}

const struct benchmark benchmark_tokenizer_unicode = {
    .name = "tokenizer-unicode",
    .count = ELEMENTS,
    .prepare = prepare,
    .run = run,
    .output_kind = HALFWORDS,
    .output.halfwords = output,
};
