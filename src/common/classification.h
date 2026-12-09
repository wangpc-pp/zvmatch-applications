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

#ifndef __riscv_vector

#else

#include <riscv_vector.h>

#ifndef __riscv_zvmatch

static inline vbool2_t match_u8_keys(vuint8m4_t values, const uint8_t *keys,
                                     size_t key_count, size_t vl) {
  vbool2_t result = __riscv_vmseq_vx_u8m4_b2(values, keys[0], vl);
  for (size_t key = 1; key != key_count; ++key) {
    vbool2_t equal = __riscv_vmseq_vx_u8m4_b2(values, keys[key], vl);
    result = __riscv_vmor_mm_b2(result, equal, vl);
  }
  return result;
}

static inline vbool4_t match_u16_keys(vuint16m4_t values, const uint16_t *keys,
                                      size_t key_count, size_t vl) {
  vbool4_t result = __riscv_vmseq_vx_u16m4_b4(values, keys[0], vl);
  for (size_t key = 1; key != key_count; ++key) {
    vbool4_t equal = __riscv_vmseq_vx_u16m4_b4(values, keys[key], vl);
    result = __riscv_vmor_mm_b4(result, equal, vl);
  }
  return result;
}

static inline vuint8m4_t materialize_u8(vbool2_t mask, uint8_t value,
                                        size_t vl) {
  vuint8m4_t zero = __riscv_vmv_v_x_u8m4(0, vl);
  return __riscv_vmerge_vxm_u8m4(zero, value, mask, vl);
}

static inline vuint16m4_t materialize_u16(vbool4_t mask, uint16_t value,
                                          size_t vl) {
  vuint16m4_t zero = __riscv_vmv_v_x_u16m4(0, vl);
  return __riscv_vmerge_vxm_u16m4(zero, value, mask, vl);
}

static inline void classify_u8(const uint8_t *input, uint8_t *output,
                               size_t count, const uint8_t *keys,
                               size_t key_count) {
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e8m4(count);
    vuint8m4_t values = __riscv_vle8_v_u8m4(input, vl);
    vbool2_t matches = match_u8_keys(values, keys, key_count, vl);
    vuint8m4_t result = materialize_u8(matches, UINT8_C(1), vl);
    __riscv_vse8_v_u8m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

static inline void classify_u16(const uint16_t *input, uint16_t *output,
                                size_t count, const uint16_t *keys,
                                size_t key_count) {
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e16m4(count);
    vuint16m4_t values = __riscv_vle16_v_u16m4(input, vl);
    vbool4_t matches = match_u16_keys(values, keys, key_count, vl);
    vuint16m4_t result = materialize_u16(matches, UINT16_C(1), vl);
    __riscv_vse16_v_u16m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

#else

#include "zvmatch_keys.h"

static inline vuint8m4_t materialize_u8(vbool2_t mask, uint8_t value, size_t vl,
                                        vuint8m4_t zero) {
  return __riscv_vmerge_vxm_u8m4(zero, value, mask, vl);
}

static inline vuint16m4_t materialize_u16(vbool4_t mask, uint16_t value,
                                          size_t vl, vuint16m4_t zero) {
  return __riscv_vmerge_vxm_u16m4(zero, value, mask, vl);
}

#ifdef ZVMATCH_VX_ONLY

__attribute__((always_inline)) static inline uintptr_t
pack_u8(const uint8_t k0, const uint8_t k1, const uint8_t k2, const uint8_t k3,
        const uint8_t k4, const uint8_t k5, const uint8_t k6,
        const uint8_t k7) {
  return (uintptr_t)k0 | ((uintptr_t)k1 << 8) | ((uintptr_t)k2 << 16) |
         ((uintptr_t)k3 << 24) | ((uintptr_t)k4 << 32) | ((uintptr_t)k5 << 40) |
         ((uintptr_t)k6 << 48) | ((uintptr_t)k7 << 56);
}

__attribute__((always_inline)) static inline uintptr_t
pack_u16(const uint16_t k0, const uint16_t k1, const uint16_t k2,
         const uint16_t k3) {
  return (uintptr_t)k0 | ((uintptr_t)k1 << 16) | ((uintptr_t)k2 << 32) |
         ((uintptr_t)k3 << 48);
}

__attribute__((always_inline)) static inline void
classify_u8_vx(const uint8_t *input, uint8_t *output, size_t count,
               const uintptr_t *packs, size_t num_packs) {
  size_t vlmax = __riscv_vsetvlmax_e8m4();
  vuint8m4_t zero = __riscv_vmv_v_x_u8m4(0, vlmax);
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e8m4(count);
    vuint8m4_t values = __riscv_vle8_v_u8m4(input, vl);
    vbool2_t matches = __riscv_vmmatch_vx_u8m4_b2(values, packs[0], vl);
    for (size_t p = 1; p != num_packs; ++p) {
      vbool2_t next = __riscv_vmmatch_vx_u8m4_b2(values, packs[p], vl);
      matches = __riscv_vmor_mm_b2(matches, next, vl);
    }
    vuint8m4_t result = materialize_u8(matches, UINT8_C(1), vl, zero);
    __riscv_vse8_v_u8m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

__attribute__((always_inline)) static inline void
classify_u16_vx(const uint16_t *input, uint16_t *output, size_t count,
                const uintptr_t *packs, size_t num_packs) {
  size_t vlmax = __riscv_vsetvlmax_e16m4();
  vuint16m4_t zero = __riscv_vmv_v_x_u16m4(0, vlmax);
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e16m4(count);
    vuint16m4_t values = __riscv_vle16_v_u16m4(input, vl);
    vbool4_t matches = __riscv_vmmatch_vx_u16m4_b4(values, packs[0], vl);
    for (size_t p = 1; p != num_packs; ++p) {
      vbool4_t next = __riscv_vmmatch_vx_u16m4_b4(values, packs[p], vl);
      matches = __riscv_vmor_mm_b4(matches, next, vl);
    }
    vuint16m4_t result = materialize_u16(matches, UINT16_C(1), vl, zero);
    __riscv_vse16_v_u16m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

#else

__attribute__((always_inline)) static inline void
classify_u8_vs(const uint8_t *input, uint8_t *output, size_t count,
               const uint8_t *keys, size_t key_count, size_t key_group_count) {
  vuint8m1_t key0 = load_u8_keyset(keys, key_count);
  vuint8m1_t key1 = key0;
  vuint8m1_t key2 = key0;
  if (key_group_count > 1)
    key1 = load_u8_keyset(keys + 16, key_count - 16);
  if (key_group_count > 2)
    key2 = load_u8_keyset(keys + 32, key_count - 32);
  size_t vlmax = __riscv_vsetvlmax_e8m4();
  vuint8m4_t zero = __riscv_vmv_v_x_u8m4(0, vlmax);
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e8m4(count);
    vuint8m4_t values = __riscv_vle8_v_u8m4(input, vl);
    vbool2_t matches = __riscv_vmmatch_vs_u8m4_b2(values, key0, vl);
    if (key_group_count > 1) {
      vbool2_t next = __riscv_vmmatch_vs_u8m4_b2(values, key1, vl);
      matches = __riscv_vmor_mm_b2(matches, next, vl);
    }
    if (key_group_count > 2) {
      vbool2_t next = __riscv_vmmatch_vs_u8m4_b2(values, key2, vl);
      matches = __riscv_vmor_mm_b2(matches, next, vl);
    }
    vuint8m4_t result = materialize_u8(matches, UINT8_C(1), vl, zero);
    __riscv_vse8_v_u8m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

__attribute__((always_inline)) static inline void
classify_u16_vs(const uint16_t *input, uint16_t *output, size_t count,
                const uint16_t *keys, size_t key_count,
                size_t key_group_count) {
  vuint16m1_t key0 = load_u16_keyset(keys, key_count);
  vuint16m1_t key1 = key0;
  vuint16m1_t key2 = key0;
  vuint16m1_t key3 = key0;
  if (key_group_count > 1)
    key1 = load_u16_keyset(keys + 8, key_count - 8);
  if (key_group_count > 2)
    key2 = load_u16_keyset(keys + 16, key_count - 16);
  if (key_group_count > 3)
    key3 = load_u16_keyset(keys + 24, key_count - 24);
  size_t vlmax = __riscv_vsetvlmax_e16m4();
  vuint16m4_t zero = __riscv_vmv_v_x_u16m4(0, vlmax);
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e16m4(count);
    vuint16m4_t values = __riscv_vle16_v_u16m4(input, vl);
    vbool4_t matches = __riscv_vmmatch_vs_u16m4_b4(values, key0, vl);
    if (key_group_count > 1) {
      vbool4_t next = __riscv_vmmatch_vs_u16m4_b4(values, key1, vl);
      matches = __riscv_vmor_mm_b4(matches, next, vl);
    }
    if (key_group_count > 2) {
      vbool4_t next = __riscv_vmmatch_vs_u16m4_b4(values, key2, vl);
      matches = __riscv_vmor_mm_b4(matches, next, vl);
    }
    if (key_group_count > 3) {
      vbool4_t next = __riscv_vmmatch_vs_u16m4_b4(values, key3, vl);
      matches = __riscv_vmor_mm_b4(matches, next, vl);
    }
    vuint16m4_t result = materialize_u16(matches, UINT16_C(1), vl, zero);
    __riscv_vse16_v_u16m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

__attribute__((always_inline)) static inline void
classify_u8_single_block(const uint8_t *input, uint8_t *output, size_t count,
                         const uint8_t *keys, size_t key_count) {
  zvmatch_u8_keys_t key_block = prepare_u8_keys(keys, key_count);
  size_t vlmax = __riscv_vsetvlmax_e8m4();
  vuint8m4_t zero = __riscv_vmv_v_x_u8m4(0, vlmax);
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e8m4(count);
    vuint8m4_t values = __riscv_vle8_v_u8m4(input, vl);
    vbool2_t matches = match_u8m4(values, key_block, vl);
    vuint8m4_t result = materialize_u8(matches, UINT8_C(1), vl, zero);
    __riscv_vse8_v_u8m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

static inline void classify_u16_single_block(const uint16_t *input,
                                             uint16_t *output, size_t count,
                                             const uint16_t *keys,
                                             size_t key_count) {
  zvmatch_u16_keys_t key_block = prepare_u16_keys(keys, key_count);
  size_t vlmax = __riscv_vsetvlmax_e16m4();
  vuint16m4_t zero = __riscv_vmv_v_x_u16m4(0, vlmax);
  while (count != 0) {
    size_t vl = __riscv_vsetvl_e16m4(count);
    vuint16m4_t values = __riscv_vle16_v_u16m4(input, vl);
    vbool4_t matches = match_u16m4(values, key_block, vl);
    vuint16m4_t result = materialize_u16(matches, UINT16_C(1), vl, zero);
    __riscv_vse16_v_u16m4(output, result, vl);
    input += vl;
    output += vl;
    count -= vl;
  }
}

#endif
#endif
#endif

#endif
