#include "classification.h"
#include "keys.h"
#include "workloads.h"

void tokenizer_bert_ascii_boundaries(const uint8_t *input, uint8_t *output,
                                     size_t count) {
  classify_u8(input, output, count, tokenizer_ascii_keys,
              tokenizer_ascii_key_count);
}
