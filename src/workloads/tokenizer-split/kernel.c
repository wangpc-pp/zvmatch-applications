#include "classification.h"
#include "workloads.h"

const uint8_t tokenizer_split_keys[8] = {' ', '\t', '\n', '\r',
                                         ',', ':',  '"',  '\\'};

void tokenizer_split_bytes(const uint8_t *input, uint8_t *output,
                           size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t packs[1] = {
      pack_u8(' ', '\t', '\n', '\r', ',', ':', '"', '\\')};
  classify_u8_vx(input, output, count, packs, 1);
#else
  classify_u8_single_block(input, output, count, tokenizer_split_keys, 8);
#endif
#elif defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u8(input, output, count, tokenizer_split_keys, 8);
#elif defined(__riscv_vector)
  classify_u8(input, output, count, tokenizer_split_keys, 8);
#else
  for (size_t index = 0; index != count; ++index)
    output[index] = contains_u8(input[index], tokenizer_split_keys, 8);
#endif
}
