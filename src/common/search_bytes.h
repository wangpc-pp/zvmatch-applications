#ifndef ZVMATCH_SEARCH_BYTES_H
#define ZVMATCH_SEARCH_BYTES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
#include "arm_match.h"
#elif defined(__riscv_vector)
#include <riscv_vector.h>
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif
#endif

enum byte_search { FIRST_OF, FIRST_OF_TWO, FIRST_NOT_OF, ANY_OF };

// Specialize the scan for the requested result before entering its hot loop.
__attribute__((always_inline)) static inline size_t
search_u8(const uint8_t *input, size_t count, const uint8_t *keys,
          size_t key_count, enum byte_search search) {
  if (key_count == 0)
    return search == FIRST_NOT_OF ? 0 : count;

#ifdef __riscv_vector
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  uintptr_t packed = pack_byte_keys(keys, key_count);
  uintptr_t packed_high =
      key_count > 8 ? pack_byte_keys(keys + 8, key_count - 8) : 0;
#else
#ifdef ZVMATCH_VS_ONLY
  const bool use_vs = true;
#else
  const bool use_vs = key_count > 8;
#endif
  uintptr_t packed = 0;
  vuint8m1_t key_group;
  if (use_vs)
    key_group = load_u8_keyset(keys, key_count);
  else
    packed = pack_byte_keys(keys, key_count);
#endif
#endif
  for (size_t i = 0; i < count;) {
    size_t vl = __riscv_vsetvl_e8m1(count - i);
    vuint8m1_t values = __riscv_vle8_v_u8m1(input + i, vl);
    vbool8_t mask;
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
    mask = __riscv_vmmatch_vx_u8m1_b8(values, packed, vl);
    if (key_count > 8) {
      vbool8_t high = __riscv_vmmatch_vx_u8m1_b8(values, packed_high, vl);
      mask = __riscv_vmor_mm_b8(mask, high, vl);
    }
#else
    if (use_vs)
      mask = __riscv_vmmatch_vs_u8m1_b8(values, key_group, vl);
    else
      mask = __riscv_vmmatch_vx_u8m1_b8(values, packed, vl);
#endif
    if (search == FIRST_NOT_OF)
      mask = __riscv_vmnot_m_b8(mask, vl);
    if (search == ANY_OF && __riscv_vcpop_m_b8(mask, vl) != 0)
      return i;
#else
    if (search == FIRST_OF_TWO) {
      vbool8_t first = __riscv_vmseq_vx_u8m1_b8(values, keys[0], vl);
      vbool8_t second = __riscv_vmseq_vx_u8m1_b8(values, keys[1], vl);
      mask = __riscv_vmor_mm_b8(first, second, vl);
    } else {
      mask = __riscv_vmsne_vx_u8m1_b8(values, keys[0], vl);
      for (size_t k = 1; k < key_count; ++k)
        mask = __riscv_vmsne_vx_u8m1_b8_mu(mask, mask, values, keys[k], vl);
      if (search == FIRST_OF)
        mask = __riscv_vmnot_m_b8(mask, vl);
    }
    if (search == ANY_OF && __riscv_vcpop_m_b8(mask, vl) != vl)
      return i;
#endif
    if (search != ANY_OF) {
      long first = __riscv_vfirst_m_b8(mask, vl);
      if (first >= 0)
        return i + (size_t)first;
    }
    i += vl;
  }
#elif defined(ZVMATCH_SVE2)
  svuint8_t key_block = sve_keys_u8(keys, key_count);
  for (size_t i = 0; i < count; i += svcntb()) {
    svbool_t active = svwhilelt_b8(i, count);
    svuint8_t values = svld1_u8(active, input + i);
    svbool_t hits = search == FIRST_NOT_OF
                        ? svnmatch_u8(active, values, key_block)
                        : svmatch_u8(active, values, key_block);
    if (svptest_any(active, hits))
      return search == ANY_OF ? i : i + sve_first_u8(active, hits);
  }
#elif defined(ZVMATCH_NEON)
  for (size_t i = 0; i < count;) {
    size_t lanes = count - i < 16 ? count - i : 16;
    uint8x16_t hits =
        neon_match_u8(neon_load_u8(input + i, lanes), keys, key_count);
    if (search == FIRST_NOT_OF)
      hits = vmvnq_u8(hits);
    if (search == ANY_OF && lanes == 16) {
      if (vmaxvq_u8(hits))
        return i;
    } else {
      unsigned mask = neon_bits_u8(hits, lanes);
      if (mask)
        return i + (size_t)__builtin_ctz(mask);
    }
    i += lanes;
  }
#else
  for (size_t i = 0; i < count; ++i) {
    size_t k = 0;
    while (k < key_count && input[i] != keys[k])
      ++k;
    if ((k < key_count) != (search == FIRST_NOT_OF))
      return i;
  }
#endif
  return count;
}

#endif
