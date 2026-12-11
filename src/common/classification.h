#ifndef ZVMATCH_CLASSIFICATION_H
#define ZVMATCH_CLASSIFICATION_H

#include <stddef.h>
#include <stdint.h>

#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
#include "arm_match.h"
#endif

static inline uint8_t contains_u8(uint8_t value, const uint8_t *keys,
                                  size_t key_count) {
  for (size_t key = 0; key != key_count; ++key)
    if (value == keys[key])
      return UINT8_C(1);
  return UINT8_C(0);
}

static inline uint16_t contains_u16(uint16_t value, const uint16_t *keys,
                                    size_t key_count) {
  for (size_t key = 0; key != key_count; ++key)
    if (value == keys[key])
      return UINT16_C(1);
  return UINT16_C(0);
}

#ifdef __riscv_vector

#include "rvv_query.h"

#ifndef __riscv_zvmatch

static inline rvv_mask8_t match_u8_keys(rvv_u8_t values, const uint8_t *keys,
                                        size_t key_count, size_t vl) {
  rvv_mask8_t result = rvv_cmpeq_vx_u8(values, keys[0], vl);
  for (size_t key = 1; key != key_count; ++key) {
    rvv_mask8_t equal = rvv_cmpeq_vx_u8(values, keys[key], vl);
    result = rvv_mask_or8(result, equal, vl);
  }
  return result;
}

static inline rvv_mask16_t match_u16_keys(rvv_u16_t values,
                                          const uint16_t *keys,
                                          size_t key_count, size_t vl) {
  rvv_mask16_t result = rvv_cmpeq_vx_u16(values, keys[0], vl);
  for (size_t key = 1; key != key_count; ++key) {
    rvv_mask16_t equal = rvv_cmpeq_vx_u16(values, keys[key], vl);
    result = rvv_mask_or16(result, equal, vl);
  }
  return result;
}

static inline rvv_u8_t materialize_u8(rvv_mask8_t mask, uint8_t value,
                                      size_t vl) {
  rvv_u8_t zero = rvv_move_u8(0, vl);
  return rvv_merge_u8(zero, value, mask, vl);
}

static inline rvv_u16_t materialize_u16(rvv_mask16_t mask, uint16_t value,
                                        size_t vl) {
  rvv_u16_t zero = rvv_move_u16(0, vl);
  return rvv_merge_u16(zero, value, mask, vl);
}

static inline void classify_u8(const uint8_t *input, uint8_t *output,
                               size_t count, const uint8_t *keys,
                               size_t key_count) {
  while (count != 0) {
    size_t vl = rvv_setvl_e8(count);
    rvv_u8_t values = rvv_load_u8(input, vl);
    rvv_mask8_t matches = match_u8_keys(values, keys, key_count, vl);
    rvv_u8_t result = materialize_u8(matches, UINT8_C(1), vl);
    rvv_store_u8(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

static inline void classify_u16(const uint16_t *input, uint16_t *output,
                                size_t count, const uint16_t *keys,
                                size_t key_count) {
  while (count != 0) {
    size_t vl = rvv_setvl_e16(count);
    rvv_u16_t values = rvv_load_u16(input, vl);
    rvv_mask16_t matches = match_u16_keys(values, keys, key_count, vl);
    rvv_u16_t result = materialize_u16(matches, UINT16_C(1), vl);
    rvv_store_u16(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

#else

#include "zvmatch_keys.h"

static inline rvv_u8_t materialize_u8(rvv_mask8_t mask, uint8_t value,
                                      size_t vl, rvv_u8_t zero) {
  return rvv_merge_u8(zero, value, mask, vl);
}

static inline rvv_u16_t materialize_u16(rvv_mask16_t mask, uint16_t value,
                                        size_t vl, rvv_u16_t zero) {
  return rvv_merge_u16(zero, value, mask, vl);
}

#ifndef ZVMATCH_VS_ONLY

__attribute__((always_inline)) static inline void
classify_u8_vx(const uint8_t *input, uint8_t *output, size_t count,
               const uint8_t *keys, size_t key_count) {
  size_t num_packs = (key_count + 7) / 8;
  uintptr_t packs[num_packs];
  for (size_t p = 0; p < num_packs; ++p) {
    size_t offset = p * 8;
    packs[p] = load_byte_keys(keys + offset);
  }
  size_t vlmax = rvv_setvlmax_e8();
  rvv_u8_t zero = rvv_move_u8(0, vlmax);
  while (count != 0) {
    size_t vl = rvv_setvl_e8(count);
    rvv_u8_t values = rvv_load_u8(input, vl);
    rvv_mask8_t matches = rvv_match_vx_u8(values, packs[0], vl);
    for (size_t p = 1; p != num_packs; ++p) {
      rvv_mask8_t next = rvv_match_vx_u8(values, packs[p], vl);
      matches = rvv_mask_or8(matches, next, vl);
    }
    rvv_u8_t result = materialize_u8(matches, UINT8_C(1), vl, zero);
    rvv_store_u8(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

__attribute__((always_inline)) static inline void
classify_u16_vx(const uint16_t *input, uint16_t *output, size_t count,
                const uint16_t *keys, size_t key_count) {
  size_t num_packs = (key_count + 3) / 4;
  uintptr_t packs[num_packs];
  for (size_t p = 0; p < num_packs; ++p) {
    size_t offset = p * 4;
    packs[p] = load_halfword_keys(keys + offset);
  }
  size_t vlmax = rvv_setvlmax_e16();
  rvv_u16_t zero = rvv_move_u16(0, vlmax);
  while (count != 0) {
    size_t vl = rvv_setvl_e16(count);
    rvv_u16_t values = rvv_load_u16(input, vl);
    rvv_mask16_t matches = rvv_match_vx_u16(values, packs[0], vl);
    for (size_t p = 1; p != num_packs; ++p) {
      rvv_mask16_t next = rvv_match_vx_u16(values, packs[p], vl);
      matches = rvv_mask_or16(matches, next, vl);
    }
    rvv_u16_t result = materialize_u16(matches, UINT16_C(1), vl, zero);
    rvv_store_u16(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

#endif

#ifndef ZVMATCH_VX_ONLY

__attribute__((always_inline)) static inline void
classify_u8_vs(const uint8_t *input, uint8_t *output, size_t count,
               const uint8_t *keys, size_t key_count) {
  size_t vlmax = rvv_setvlmax_e8();
  rvv_u8_t zero = rvv_move_u8(0, vlmax);
  vuint8m1_t key0 = load_u8_keyblock(keys);
  vuint8m1_t key1 = key0;
  vuint8m1_t key2 = key0;
  if (key_count > 16)
    key1 = load_u8_keyblock(keys + 16);
  if (key_count > 32)
    key2 = load_u8_keyblock(keys + 32);
  while (count != 0) {
    size_t vl = rvv_setvl_e8(count);
    rvv_u8_t values = rvv_load_u8(input, vl);
    rvv_mask8_t matches = rvv_match_vs_u8(values, key0, vl);
    if (key_count > 16) {
      rvv_mask8_t next = rvv_match_vs_u8(values, key1, vl);
      matches = rvv_mask_or8(matches, next, vl);
    }
    if (key_count > 32) {
      rvv_mask8_t next = rvv_match_vs_u8(values, key2, vl);
      matches = rvv_mask_or8(matches, next, vl);
    }
    rvv_u8_t result = materialize_u8(matches, UINT8_C(1), vl, zero);
    rvv_store_u8(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

__attribute__((always_inline)) static inline void
classify_u16_vs(const uint16_t *input, uint16_t *output, size_t count,
                const uint16_t *keys, size_t key_count) {
  size_t vlmax = rvv_setvlmax_e16();
  rvv_u16_t zero = rvv_move_u16(0, vlmax);
  vuint16m1_t key0 = load_u16_keyblock(keys);
  vuint16m1_t key1 = key0;
  vuint16m1_t key2 = key0;
  vuint16m1_t key3 = key0;
  if (key_count > 8)
    key1 = load_u16_keyblock(keys + 8);
  if (key_count > 16)
    key2 = load_u16_keyblock(keys + 16);
  if (key_count > 24)
    key3 = load_u16_keyblock(keys + 24);
  while (count != 0) {
    size_t vl = rvv_setvl_e16(count);
    rvv_u16_t values = rvv_load_u16(input, vl);
    rvv_mask16_t matches = rvv_match_vs_u16(values, key0, vl);
    if (key_count > 8) {
      rvv_mask16_t next = rvv_match_vs_u16(values, key1, vl);
      matches = rvv_mask_or16(matches, next, vl);
    }
    if (key_count > 16) {
      rvv_mask16_t next = rvv_match_vs_u16(values, key2, vl);
      matches = rvv_mask_or16(matches, next, vl);
    }
    if (key_count > 24) {
      rvv_mask16_t next = rvv_match_vs_u16(values, key3, vl);
      matches = rvv_mask_or16(matches, next, vl);
    }
    rvv_u16_t result = materialize_u16(matches, UINT16_C(1), vl, zero);
    rvv_store_u16(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

#endif

#if !defined(ZVMATCH_VX_ONLY) && !defined(ZVMATCH_VS_ONLY)

__attribute__((always_inline)) static inline void
classify_u8_mixed(const uint8_t *input, uint8_t *output, size_t count,
                  const uint8_t *keys, size_t key_count) {
  if (key_count <= 8) {
    classify_u8_vx(input, output, count, keys, key_count);
    return;
  }

  size_t vs_count = key_count / 16;
  size_t tail_count = key_count % 16;
  if (tail_count > 8) {
    ++vs_count;
    tail_count = 0;
  }
  size_t vlmax = rvv_setvlmax_e8();
  rvv_u8_t zero = rvv_move_u8(0, vlmax);
  vuint8m1_t key0 = load_u8_keyblock(keys);
  vuint8m1_t key1 = key0;
  if (vs_count > 1)
    key1 = load_u8_keyblock(keys + 16);
  uintptr_t tail = tail_count ? load_byte_keys(keys + 16 * vs_count) : 0;

  while (count != 0) {
    size_t vl = rvv_setvl_e8(count);
    rvv_u8_t values = rvv_load_u8(input, vl);
    rvv_mask8_t matches = rvv_match_vs_u8(values, key0, vl);
    if (vs_count > 1) {
      rvv_mask8_t next = rvv_match_vs_u8(values, key1, vl);
      matches = rvv_mask_or8(matches, next, vl);
    }
    if (tail_count) {
      rvv_mask8_t next = rvv_match_vx_u8(values, tail, vl);
      matches = rvv_mask_or8(matches, next, vl);
    }
    rvv_u8_t result = materialize_u8(matches, UINT8_C(1), vl, zero);
    rvv_store_u8(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

__attribute__((always_inline)) static inline void
classify_u16_mixed(const uint16_t *input, uint16_t *output, size_t count,
                   const uint16_t *keys, size_t key_count) {
  if (key_count <= 4) {
    classify_u16_vx(input, output, count, keys, key_count);
    return;
  }

  size_t vs_count = key_count / 8;
  size_t tail_count = key_count % 8;
  if (tail_count > 4) {
    ++vs_count;
    tail_count = 0;
  }
  size_t vlmax = rvv_setvlmax_e16();
  rvv_u16_t zero = rvv_move_u16(0, vlmax);
  vuint16m1_t key0 = load_u16_keyblock(keys);
  vuint16m1_t key1 = key0;
  vuint16m1_t key2 = key0;
  if (vs_count > 1)
    key1 = load_u16_keyblock(keys + 8);
  if (vs_count > 2)
    key2 = load_u16_keyblock(keys + 16);
  uintptr_t tail = tail_count ? load_halfword_keys(keys + 8 * vs_count) : 0;

  while (count != 0) {
    size_t vl = rvv_setvl_e16(count);
    rvv_u16_t values = rvv_load_u16(input, vl);
    rvv_mask16_t matches = rvv_match_vs_u16(values, key0, vl);
    if (vs_count > 1) {
      rvv_mask16_t next = rvv_match_vs_u16(values, key1, vl);
      matches = rvv_mask_or16(matches, next, vl);
    }
    if (vs_count > 2) {
      rvv_mask16_t next = rvv_match_vs_u16(values, key2, vl);
      matches = rvv_mask_or16(matches, next, vl);
    }
    if (tail_count) {
      rvv_mask16_t next = rvv_match_vx_u16(values, tail, vl);
      matches = rvv_mask_or16(matches, next, vl);
    }
    rvv_u16_t result = materialize_u16(matches, UINT16_C(1), vl, zero);
    rvv_store_u16(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

#endif

__attribute__((always_inline)) static inline void
classify_u8(const uint8_t *input, uint8_t *output, size_t count,
            const uint8_t *keys, size_t key_count) {
#ifdef ZVMATCH_VX_ONLY
  classify_u8_vx(input, output, count, keys, key_count);
#elif defined(ZVMATCH_VS_ONLY)
  classify_u8_vs(input, output, count, keys, key_count);
#else
  classify_u8_mixed(input, output, count, keys, key_count);
#endif
}

__attribute__((always_inline)) static inline void
classify_u16(const uint16_t *input, uint16_t *output, size_t count,
             const uint16_t *keys, size_t key_count) {
#ifdef ZVMATCH_VX_ONLY
  classify_u16_vx(input, output, count, keys, key_count);
#elif defined(ZVMATCH_VS_ONLY)
  classify_u16_vs(input, output, count, keys, key_count);
#else
  classify_u16_mixed(input, output, count, keys, key_count);
#endif
}

#endif

#else

static inline void classify_u8(const uint8_t *input, uint8_t *output,
                               size_t count, const uint8_t *keys,
                               size_t key_count) {
#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u8(input, output, count, keys, key_count);
#else
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u8(input[i], keys, key_count);
#endif
}

static inline void classify_u16(const uint16_t *input, uint16_t *output,
                                size_t count, const uint16_t *keys,
                                size_t key_count) {
#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
  arm_classify_u16(input, output, count, keys, key_count);
#else
  for (size_t i = 0; i < count; ++i)
    output[i] = contains_u16(input[i], keys, key_count);
#endif
}

#endif

#endif
