#include "classification.h"
#include "keys.h"
#include "workloads.h"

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
