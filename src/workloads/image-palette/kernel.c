#include "classification.h"
#include "workloads.h"

const uint8_t palette_keys[] = {
    UINT8_C(0x00), UINT8_C(0x12), UINT8_C(0x24), UINT8_C(0x36),
    UINT8_C(0x48), UINT8_C(0x5a), UINT8_C(0x6c), UINT8_C(0x7e),
    UINT8_C(0x80), UINT8_C(0x92), UINT8_C(0xa4), UINT8_C(0xb6),
    UINT8_C(0xc8), UINT8_C(0xda), UINT8_C(0xec), UINT8_C(0xfe),
};
const size_t palette_key_count = sizeof(palette_keys) / sizeof(palette_keys[0]);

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
