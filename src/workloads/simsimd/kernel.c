#include "workloads.h"

#ifdef __riscv_vector
#include <riscv_vector.h>
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif

static size_t overlap_block(const uint16_t *a, size_t na, const uint16_t *b,
                            size_t nb) {
  vuint16m1_t values = __riscv_vle16_v_u16m1(a, na);
  vbool16_t matches;
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  matches = __riscv_vmmatch_vx_u16m1_b16(values, pack_halfword_keys(b, nb), na);
  if (nb > 4) {
    uintptr_t high = pack_halfword_keys(b + 4, nb - 4);
    vbool16_t next = __riscv_vmmatch_vx_u16m1_b16(values, high, na);
    matches = __riscv_vmor_mm_b16(matches, next, na);
  }
#else
  vuint16m1_t keys = load_u16_keyset(b, nb);
  matches = __riscv_vmmatch_vs_u16m1_b16(values, keys, na);
#endif
#else
  vbool16_t misses = __riscv_vmsne_vx_u16m1_b16(values, b[0], na);
  for (size_t i = 1; i < nb; ++i)
    misses = __riscv_vmsne_vx_u16m1_b16_mu(misses, misses, values, b[i], na);
  matches = __riscv_vmnot_m_b16(misses, na);
#endif
  return __riscv_vcpop_m_b16(matches, na);
}
#endif

size_t intersect_u16(const uint16_t *a, size_t a_count, const uint16_t *b,
                     size_t b_count) {
  size_t common = 0;
  while (a_count != 0 && b_count != 0) {
#ifdef __riscv_vector
    size_t na = a_count < 8 ? a_count : 8;
    size_t nb = b_count < 8 ? b_count : 8;
    uint16_t a_last = a[na - 1];
    uint16_t b_last = b[nb - 1];
    if (a_last >= b[0] && b_last >= a[0])
      common += overlap_block(a, na, b, nb);
#else
    size_t na = 1;
    size_t nb = 1;
    uint16_t a_last = a[0];
    uint16_t b_last = b[0];
    common += a_last == b_last;
#endif
    // The range with the lower maximum cannot match a later block.
    if (a_last <= b_last) {
      a += na;
      a_count -= na;
    }
    if (b_last <= a_last) {
      b += nb;
      b_count -= nb;
    }
  }
  return common;
}
