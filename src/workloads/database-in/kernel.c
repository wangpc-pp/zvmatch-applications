#include "classification.h"
#include "workloads.h"

const uint16_t database_keys[] = {
    UINT16_C(7),     UINT16_C(42),    UINT16_C(99),    UINT16_C(256),
    UINT16_C(1024),  UINT16_C(4096),  UINT16_C(8191),  UINT16_C(12345),
    UINT16_C(16384), UINT16_C(32767), UINT16_C(49152), UINT16_C(65521),
};
const size_t database_key_count =
    sizeof(database_keys) / sizeof(database_keys[0]);

void database_u16_membership(const uint16_t *input, uint16_t *output,
                             size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t packs[3] = {
      pack_u16(7, 42, 99, 256),
      pack_u16(1024, 4096, 8191, 12345),
      pack_u16(16384, 32767, 49152, 65521),
  };
  classify_u16_vx(input, output, count, packs, 3);
#else
  classify_u16_vs(input, output, count, database_keys, database_key_count, 2);
#endif
#elif defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u16(input, output, count, database_keys, database_key_count);
#elif defined(__riscv_vector)
  classify_u16(input, output, count, database_keys, database_key_count);
#else
  for (size_t index = 0; index != count; ++index)
    output[index] =
        contains_u16(input[index], database_keys, database_key_count);
#endif
}
