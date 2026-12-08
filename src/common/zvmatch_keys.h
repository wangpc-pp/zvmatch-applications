#ifndef ZVMATCH_KEYS_H
#define ZVMATCH_KEYS_H

#include <riscv_vector.h>
#include <stddef.h>
#include <stdint.h>

static inline uintptr_t pack_byte_keys(const uint8_t *keys, size_t count) {
  uintptr_t packed = 0;
  for (size_t i = 0; i < 8; ++i)
    packed |= (uintptr_t)keys[i < count ? i : 0] << (8 * i);
  return packed;
}

static inline uintptr_t pack_halfword_keys(const uint16_t *keys, size_t count) {
  uintptr_t packed = 0;
  for (size_t i = 0; i < 4; ++i)
    packed |= (uintptr_t)keys[i < count ? i : 0] << (16 * i);
  return packed;
}

// Zvmatch requires Zvl128b. A .vs operand uses the low 128 bits of one
// register, independent of the query VL and LMUL.
// Initialize unused key slots by duplicating the first valid key.
static inline vuint8m1_t load_u8_keyset(const uint8_t *keys, size_t count) {
  if (count >= 16)
    return __riscv_vle8_v_u8m1(keys, 16);
  vuint8m1_t fill = __riscv_vmv_v_x_u8m1(keys[0], 16);
  if (count == 1)
    return fill;
  return __riscv_vle8_v_u8m1_tu(fill, keys, count);
}

static inline vuint16m1_t load_u16_keyset(const uint16_t *keys, size_t count) {
  if (count >= 8)
    return __riscv_vle16_v_u16m1(keys, 8);
  vuint16m1_t fill = __riscv_vmv_v_x_u16m1(keys[0], 8);
  if (count == 1)
    return fill;
  return __riscv_vle16_v_u16m1_tu(fill, keys, count);
}

// Select the operand type and instruction for a key set that fits either
// form. The mixed build uses .vx for these sets.
#ifdef ZVMATCH_VS_ONLY
typedef vuint8m1_t zvmatch_u8_keys_t;
typedef vuint16m1_t zvmatch_u16_keys_t;
#define prepare_u8_keys load_u8_keyset
#define prepare_u16_keys load_u16_keyset
#define match_u8m1 __riscv_vmmatch_vs_u8m1_b8
#define match_u8m4 __riscv_vmmatch_vs_u8m4_b2
#define match_u16m4 __riscv_vmmatch_vs_u16m4_b4
#else
typedef uintptr_t zvmatch_u8_keys_t;
typedef uintptr_t zvmatch_u16_keys_t;
#define prepare_u8_keys pack_byte_keys
#define prepare_u16_keys pack_halfword_keys
#define match_u8m1 __riscv_vmmatch_vx_u8m1_b8
#define match_u8m4 __riscv_vmmatch_vx_u8m4_b2
#define match_u16m4 __riscv_vmmatch_vx_u16m4_b4
#endif

#endif
