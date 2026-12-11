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
  uintptr_t packed = load_halfword_keys(keys);
  uintptr_t packed_high = key_count > 4 ? load_halfword_keys(keys + 4) : 0;
#else
  // Runtime keys are cheaper to load directly than to pack into an integer.
  vuint16m1_t key_group = load_u16_keyblock(keys);
#endif
#endif
  for (size_t i = 0; i < count;) {
    size_t vl = rvv_setvl_e16(count - i);
    rvv_u16_t values = rvv_load_u16(input + i, vl);
    rvv_mask16_t mask;
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
    mask = rvv_match_vx_u16(values, packed, vl);
    if (key_count > 4) {
      rvv_mask16_t high = rvv_match_vx_u16(values, packed_high, vl);
      mask = rvv_mask_or16(mask, high, vl);
    }
#else
    mask = rvv_match_vs_u16(values, key_group, vl);
#endif
#else
    mask = rvv_cmpne_vx_u16(values, keys[0], vl);
    for (size_t k = 1; k < key_count; ++k)
      mask = rvv_cmpne_vx_u16_mu(mask, mask, values, keys[k], vl);
    mask = rvv_mask_not16(mask, vl);
#endif
    long first = rvv_mask_first16(mask, vl);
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
