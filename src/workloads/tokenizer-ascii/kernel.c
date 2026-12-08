#include "classification.h"
#include "workloads.h"

const uint8_t tokenizer_ascii_keys[] = {
    '\t', '\n', '\v', '\f', '\r', ' ', '!', '"', '#', '$', '%', '&', '\'',
    '(',  ')',  '*',  '+',  ',',  '-', '.', '/', ':', ';', '<', '=', '>',
    '?',  '@',  '[',  '\\', ']',  '^', '_', '`', '{', '|', '}', '~',
};
const size_t tokenizer_ascii_key_count =
    sizeof(tokenizer_ascii_keys) / sizeof(tokenizer_ascii_keys[0]);

void tokenizer_bert_ascii_boundaries(const uint8_t *input, uint8_t *output,
                                     size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t packs[5] = {
      pack_u8('\t', '\n', '\v', '\f', '\r', ' ', '!', '"'),
      pack_u8('#', '$', '%', '&', '\'', '(', ')', '*'),
      pack_u8('+', ',', '-', '.', '/', ':', ';', '<'),
      pack_u8('=', '>', '?', '@', '[', '\\', ']', '^'),
      pack_u8('_', '`', '{', '|', '}', '~', '\t', '\t'),
  };
  classify_u8_vx(input, output, count, packs, 5);
#else
  classify_u8_vs(input, output, count, tokenizer_ascii_keys,
                 tokenizer_ascii_key_count, 3);
#endif
#elif defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u8(input, output, count, tokenizer_ascii_keys,
                  tokenizer_ascii_key_count);
#elif defined(__riscv_vector)
  classify_u8(input, output, count, tokenizer_ascii_keys,
              tokenizer_ascii_key_count);
#else
  for (size_t index = 0; index != count; ++index)
    output[index] = contains_u8(input[index], tokenizer_ascii_keys,
                                tokenizer_ascii_key_count);
#endif
}
