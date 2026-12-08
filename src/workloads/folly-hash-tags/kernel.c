#include "workloads.h"

#ifdef __riscv_vector
#include <riscv_vector.h>
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif
#endif

#ifdef __riscv_vector
static vbool8_t tag_matches(const uint8_t *tags, size_t vl, uint8_t tag) {
#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY)
  zvmatch_u8_keys_t key = prepare_u8_keys(&tag, 1);
  vuint8m1_t values = __riscv_vle8_v_u8m1(tags, vl);
  return match_u8m1(values, key, vl);
#else
  vuint8m1_t values = __riscv_vle8_v_u8m1(tags, vl);
  return __riscv_vmseq_vx_u8m1_b8(values, tag, vl);
#endif
}
#endif

size_t hash_tag_first(const uint8_t *tags, size_t count, uint8_t tag) {
#ifdef __riscv_vector
  size_t vl = __riscv_vsetvl_e8m1(count);
  vbool8_t mask = tag_matches(tags, vl, tag);
  long first = __riscv_vfirst_m_b8(mask, vl);
  if (first >= 0)
    return (size_t)first;
#else
  for (size_t i = 0; i < count; ++i)
    if (tags[i] == tag)
      return i;
#endif
  return count;
}

size_t hash_tag_candidate(const uint8_t *tags, const uint32_t *keys,
                          size_t count, uint8_t tag, uint32_t key) {
#ifdef __riscv_vector
  size_t vl = __riscv_vsetvl_e8m1(count);
  vbool8_t mask = tag_matches(tags, vl, tag);
  for (long first = __riscv_vfirst_m_b8(mask, vl); first >= 0;
       first = __riscv_vfirst_m_b8(mask, vl)) {
    if (keys[first] == key)
      return (size_t)first;
    vbool8_t lowest = __riscv_vmsof_m_b8(mask, vl);
    mask = __riscv_vmandn_mm_b8(mask, lowest, vl);
  }
#else
  for (size_t i = 0; i < count; ++i)
    if (tags[i] == tag && keys[i] == key)
      return i;
#endif
  return count;
}
