#ifndef ZVMATCH_SEARCH_BYTES_H
#define ZVMATCH_SEARCH_BYTES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
#include "arm_match.h"
#elif defined(__riscv_vector)
#include "rvv_query.h"
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif
#endif

enum byte_search { FIRST_OF, FIRST_OF_TWO, FIRST_NOT_OF, ANY_OF };

#ifdef __riscv_vector
__attribute__((always_inline)) static inline size_t
search_u8_rvv(const uint8_t *input, size_t count, const uint8_t *keys,
              size_t key_count, enum byte_search search) {
  for (size_t i = 0; i < count;) {
    size_t vl = rvv_setvl_e8(count - i);
    rvv_u8_t values = rvv_load_u8(input + i, vl);
    rvv_mask8_t mask;
    if (search == FIRST_OF_TWO) {
      rvv_mask8_t first = rvv_cmpeq_vx_u8(values, keys[0], vl);
      rvv_mask8_t second = rvv_cmpeq_vx_u8(values, keys[1], vl);
      mask = rvv_mask_or8(first, second, vl);
    } else {
      mask = rvv_cmpne_vx_u8(values, keys[0], vl);
      for (size_t k = 1; k < key_count; ++k)
        mask = rvv_cmpne_vx_u8_mu(mask, mask, values, keys[k], vl);
      if (search == FIRST_OF)
        mask = rvv_mask_not8(mask, vl);
    }
    if (search == ANY_OF && rvv_mask_pop8(mask, vl) != vl)
      return i;
    if (search != ANY_OF) {
      long first = rvv_mask_first8(mask, vl);
      if (first >= 0)
        return i + (size_t)first;
    }
    i += vl;
  }
  return count;
}
#endif

// Specialize the scan for the requested result before entering its hot loop.
__attribute__((always_inline)) static inline size_t
search_u8(const uint8_t *input, size_t count, const uint8_t *keys,
          size_t key_count, enum byte_search search) {
  if (key_count == 0)
    return search == FIRST_NOT_OF ? 0 : count;

#ifdef __riscv_vector
#ifndef __riscv_zvmatch
  return search_u8_rvv(input, count, keys, key_count, search);
#else
#ifdef ZVMATCH_VX_ONLY
  uintptr_t packed = load_byte_keys(keys);
  uintptr_t packed_high = key_count > 8 ? load_byte_keys(keys + 8) : 0;
#else
#ifdef ZVMATCH_VS_ONLY
  const bool use_vs = true;
#else
  // Runtime key arrays are cheaper to load as one .vs block than to pack.
  const bool use_vs = search == FIRST_OF || key_count > 8;
#endif
  uintptr_t packed = 0;
  vuint8m1_t key_group;
  if (use_vs)
    key_group = load_u8_keyblock(keys);
  else
    packed = load_byte_keys(keys);
#endif
  for (size_t i = 0; i < count;) {
    size_t vl = rvv_setvl_e8(count - i);
    rvv_u8_t values = rvv_load_u8(input + i, vl);
    rvv_mask8_t mask;
#ifdef ZVMATCH_VX_ONLY
    mask = rvv_match_vx_u8(values, packed, vl);
    if (key_count > 8) {
      rvv_mask8_t high = rvv_match_vx_u8(values, packed_high, vl);
      mask = rvv_mask_or8(mask, high, vl);
    }
#else
    if (use_vs)
      mask = rvv_match_vs_u8(values, key_group, vl);
    else
      mask = rvv_match_vx_u8(values, packed, vl);
#endif
    if (search == FIRST_NOT_OF)
      mask = rvv_mask_not8(mask, vl);
    if (search == ANY_OF && rvv_mask_pop8(mask, vl) != 0)
      return i;
    if (search != ANY_OF) {
      long first = rvv_mask_first8(mask, vl);
      if (first >= 0)
        return i + (size_t)first;
    }
    i += vl;
  }
#endif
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
