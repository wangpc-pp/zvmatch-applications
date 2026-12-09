#include "classification.h"
#include "keys.h"
#include "workloads.h"

void tokenizer_unicode_whitespace(const uint16_t *input, uint16_t *output,
                                  size_t count) {
  classify_u16(input, output, count, tokenizer_whitespace_keys,
               tokenizer_whitespace_key_count);
}
