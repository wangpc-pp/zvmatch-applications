#include "search_bytes.h"
#include "workloads.h"

size_t stl_find_first_u8(const uint8_t *input, size_t count,
                         const uint8_t *keys, size_t key_count) {
  return search_u8(input, count, keys, key_count, FIRST_OF);
}

size_t stl_find_first_u16(const uint16_t *input, size_t count,
                          const uint16_t *keys, size_t key_count) {
  if (key_count == 0)
    return count;
#ifdef __riscv_vector
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  uintptr_t packed = pack_halfword_keys(keys, key_count);
  uintptr_t packed_high =
      key_count > 4 ? pack_halfword_keys(keys + 4, key_count - 4) : 0;
#else
#ifdef ZVMATCH_VS_ONLY
  const bool use_vs = true;
#else
  const bool use_vs = key_count > 4;
#endif
  uintptr_t packed = 0;
  vuint16m1_t key_group;
  if (use_vs)
    key_group = load_u16_keyset(keys, key_count);
  else
    packed = pack_halfword_keys(keys, key_count);
#endif
#endif
  for (size_t i = 0; i < count;) {
    size_t vl = __riscv_vsetvl_e16m1(count - i);
    vuint16m1_t values = __riscv_vle16_v_u16m1(input + i, vl);
    vbool16_t mask;
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
    mask = __riscv_vmmatch_vx_u16m1_b16(values, packed, vl);
    if (key_count > 4) {
      vbool16_t high = __riscv_vmmatch_vx_u16m1_b16(values, packed_high, vl);
      mask = __riscv_vmor_mm_b16(mask, high, vl);
    }
#else
    if (use_vs)
      mask = __riscv_vmmatch_vs_u16m1_b16(values, key_group, vl);
    else
      mask = __riscv_vmmatch_vx_u16m1_b16(values, packed, vl);
#endif
#else
    mask = __riscv_vmsne_vx_u16m1_b16(values, keys[0], vl);
    for (size_t k = 1; k < key_count; ++k)
      mask = __riscv_vmsne_vx_u16m1_b16_mu(mask, mask, values, keys[k], vl);
    mask = __riscv_vmnot_m_b16(mask, vl);
#endif
    long first = __riscv_vfirst_m_b16(mask, vl);
    if (first >= 0)
      return i + (size_t)first;
    i += vl;
  }
#elif defined(ZVMATCH_SVE2)
  svuint16_t key_block = sve_keys_u16(keys, key_count);
  for (size_t i = 0; i < count; i += svcnth()) {
    svbool_t active = svwhilelt_b16(i, count);
    svuint16_t values = svld1_u16(active, input + i);
    svbool_t hits = svmatch_u16(active, values, key_block);
    if (svptest_any(active, hits))
      return i + sve_first_u16(active, hits);
  }
#elif defined(ZVMATCH_NEON)
  for (size_t i = 0; i < count;) {
    size_t lanes = count - i < 8 ? count - i : 8;
    uint16x8_t hits =
        neon_match_u16(neon_load_u16(input + i, lanes), keys, key_count);
    unsigned mask = neon_bits_u16(hits, lanes);
    if (mask)
      return i + (size_t)__builtin_ctz(mask);
    i += lanes;
  }
#else
  for (size_t i = 0; i < count; ++i)
    for (size_t k = 0; k < key_count; ++k)
      if (input[i] == keys[k])
        return i;
#endif
  return count;
}
