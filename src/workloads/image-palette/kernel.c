#include "classification.h"
#include "keys.h"
#include "workloads.h"

void image_palette_membership(const uint8_t *input, uint8_t *output,
                              size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t packs[2] = {
      pack_u8(0x00, 0x12, 0x24, 0x36, 0x48, 0x5a, 0x6c, 0x7e),
      pack_u8(0x80, 0x92, 0xa4, 0xb6, 0xc8, 0xda, 0xec, 0xfe),
  };
  classify_u8_vx(input, output, count, packs, 2);
#else
  classify_u8_vs(input, output, count, palette_keys, palette_key_count, 1);
#endif
#elif defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u8(input, output, count, palette_keys, palette_key_count);
#elif defined(__riscv_vector)
  classify_u8(input, output, count, palette_keys, palette_key_count);
#else
  for (size_t index = 0; index != count; ++index)
    output[index] = contains_u8(input[index], palette_keys, palette_key_count);
#endif
}
