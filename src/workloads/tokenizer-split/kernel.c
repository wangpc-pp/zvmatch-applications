#include "classification.h"
#include "keys.h"
#include "workloads.h"

void tokenizer_split_bytes(const uint8_t *input, uint8_t *output,
                           size_t count) {
  classify_u8(input, output, count, tokenizer_split_keys, 8);
}
