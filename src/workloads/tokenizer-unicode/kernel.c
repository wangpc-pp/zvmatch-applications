#include "classification.h"
#include "workloads.h"

const uint16_t tokenizer_whitespace_keys[] = {
    UINT16_C(0x0009), UINT16_C(0x000a), UINT16_C(0x000b), UINT16_C(0x000c),
    UINT16_C(0x000d), UINT16_C(0x0020), UINT16_C(0x0085), UINT16_C(0x00a0),
    UINT16_C(0x1680), UINT16_C(0x2000), UINT16_C(0x2001), UINT16_C(0x2002),
    UINT16_C(0x2003), UINT16_C(0x2004), UINT16_C(0x2005), UINT16_C(0x2006),
    UINT16_C(0x2007), UINT16_C(0x2008), UINT16_C(0x2009), UINT16_C(0x200a),
    UINT16_C(0x2028), UINT16_C(0x2029), UINT16_C(0x202f), UINT16_C(0x205f),
    UINT16_C(0x3000),
};
const size_t tokenizer_whitespace_key_count =
    sizeof(tokenizer_whitespace_keys) / sizeof(tokenizer_whitespace_keys[0]);

void tokenizer_unicode_whitespace(const uint16_t *input, uint16_t *output,
                                  size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t packs[7] = {
      pack_u16(0x0009, 0x000a, 0x000b, 0x000c),
      pack_u16(0x000d, 0x0020, 0x0085, 0x00a0),
      pack_u16(0x1680, 0x2000, 0x2001, 0x2002),
      pack_u16(0x2003, 0x2004, 0x2005, 0x2006),
      pack_u16(0x2007, 0x2008, 0x2009, 0x200a),
      pack_u16(0x2028, 0x2029, 0x202f, 0x205f),
      pack_u16(0x3000, 0x3000, 0x3000, 0x3000),
  };
  classify_u16_vx(input, output, count, packs, 7);
#else
  classify_u16_vs(input, output, count, tokenizer_whitespace_keys,
                  tokenizer_whitespace_key_count, 4);
#endif
#elif defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u16(input, output, count, tokenizer_whitespace_keys,
                   tokenizer_whitespace_key_count);
#elif defined(__riscv_vector)
  classify_u16(input, output, count, tokenizer_whitespace_keys,
               tokenizer_whitespace_key_count);
#else
  for (size_t index = 0; index != count; ++index)
    output[index] = contains_u16(input[index], tokenizer_whitespace_keys,
                                 tokenizer_whitespace_key_count);
#endif
}
