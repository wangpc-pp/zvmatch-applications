#include "workloads.h"

#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
#include "arm_match.h"
#elif defined(__riscv_vector)
#include <riscv_vector.h>
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif
#endif

uint64_t sonic_decimal(const uint8_t *input, size_t count, size_t *consumed) {
  size_t limit = count < 19 ? count : 19;
  size_t digits = 0;
#ifdef __riscv_vector
#ifdef __riscv_zvmatch
  static const uint8_t digit_keys[] = "0123456789";
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t low = pack_byte_keys(digit_keys, 8);
  const uintptr_t high = pack_byte_keys(digit_keys + 8, 2);
#else
  vuint8m1_t key_group = load_u8_keyset(digit_keys, 10);
#endif
#endif
  while (digits < limit) {
    size_t vl = __riscv_vsetvl_e8m1(limit - digits);
    vuint8m1_t bytes = __riscv_vle8_v_u8m1(input + digits, vl);
    vbool8_t nondigit;
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
    vbool8_t low_matches = __riscv_vmmatch_vx_u8m1_b8(bytes, low, vl);
    vbool8_t high_matches = __riscv_vmmatch_vx_u8m1_b8(bytes, high, vl);
    nondigit = __riscv_vmnor_mm_b8(low_matches, high_matches, vl);
#else
    vbool8_t is_digit = __riscv_vmmatch_vs_u8m1_b8(bytes, key_group, vl);
    nondigit = __riscv_vmnot_m_b8(is_digit, vl);
#endif
#else
    vuint8m1_t values = __riscv_vsub_vx_u8m1(bytes, '0', vl);
    nondigit = __riscv_vmsgtu_vx_u8m1_b8(values, 9, vl);
#endif
    long first = __riscv_vfirst_m_b8(nondigit, vl);
    if (first >= 0) {
      digits += (size_t)first;
      break;
    }
    digits += vl;
  }
#elif defined(ZVMATCH_SVE2)
  static const uint8_t digit_keys[] = "0123456789";
  svuint8_t key_block = sve_keys_u8(digit_keys, 10);
  while (digits < limit) {
    svbool_t active = svwhilelt_b8(digits, limit);
    svuint8_t bytes = svld1_u8(active, input + digits);
    svbool_t end = svnmatch_u8(active, bytes, key_block);
    digits += sve_first_u8(active, end);
    if (svptest_any(active, end))
      break;
  }
#elif defined(ZVMATCH_NEON)
  while (digits < limit) {
    size_t lanes = limit - digits < 16 ? limit - digits : 16;
    uint8x16_t bytes = neon_load_u8(input + digits, lanes);
    uint8x16_t values = vsubq_u8(bytes, vdupq_n_u8('0'));
    unsigned mask = neon_bits_u8(vcgtq_u8(values, vdupq_n_u8(9)), lanes);
    if (mask) {
      digits += (size_t)__builtin_ctz(mask);
      break;
    }
    digits += lanes;
  }
#else
  while (digits < limit && input[digits] >= '0' && input[digits] <= '9')
    ++digits;
#endif
  uint64_t value = 0;
  for (size_t i = 0; i < digits; ++i)
    value = value * 10 + (input[i] - '0');
  *consumed = digits;
  return value;
}
