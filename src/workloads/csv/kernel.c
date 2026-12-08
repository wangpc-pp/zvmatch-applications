#include "classification.h"
#include "workloads.h"

const uint8_t csv_keys[8] = {',', '\r', '\n', '"', ',', ',', ',', ','};

void csv_delimiter_mask(const uint8_t *input, uint8_t *output, size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t packs[1] = {
      pack_u8(',', '\r', '\n', '"', ',', ',', ',', ',')};
  classify_u8_vx(input, output, count, packs, 1);
#else
  classify_u8_single_block(input, output, count, csv_keys, 4);
#endif
#elif defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u8(input, output, count, csv_keys, 4);
#elif defined(__riscv_vector)
  classify_u8(input, output, count, csv_keys, 4);
#else
  for (size_t index = 0; index != count; ++index)
    output[index] = contains_u8(input[index], csv_keys, 4);
#endif
}
