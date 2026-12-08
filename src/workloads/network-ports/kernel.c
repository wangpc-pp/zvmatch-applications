#include "classification.h"
#include "keys.h"
#include "workloads.h"

void network_port_membership(const uint16_t *input, uint16_t *output,
                             size_t count) {
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t packs[1] = {pack_u16(22, 53, 80, 443)};
  classify_u16_vx(input, output, count, packs, 1);
#else
  classify_u16_single_block(input, output, count, network_port_keys, 4);
#endif
#elif defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u16(input, output, count, network_port_keys, 4);
#elif defined(__riscv_vector)
  classify_u16(input, output, count, network_port_keys, 4);
#else
  for (size_t index = 0; index != count; ++index)
    output[index] = contains_u16(input[index], network_port_keys, 4);
#endif
}
