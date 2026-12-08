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

// At VLEN >= 128, one m1 register holds the 128-bit key group. Repeat a
// valid key in unused slots so padding does not add another member.
static inline vuint8m1_t load_u8_keyset(const uint8_t *keys, size_t count) {
  if (count >= 16)
    return __riscv_vle8_v_u8m1(keys, 16);
  vuint8m1_t fill = __riscv_vmv_v_x_u8m1(keys[0], 16);
  return __riscv_vle8_v_u8m1_tu(fill, keys, count);
}

static inline vuint16m1_t load_u16_keyset(const uint16_t *keys, size_t count) {
  if (count >= 8)
    return __riscv_vle16_v_u16m1(keys, 8);
  vuint16m1_t fill = __riscv_vmv_v_x_u16m1(keys[0], 8);
  return __riscv_vle16_v_u16m1_tu(fill, keys, count);
}

#endif
