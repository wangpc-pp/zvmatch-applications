#include "workloads.h"

#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
#include "arm_match.h"
#elif defined(__riscv_vector)
#include "rvv_query.h"
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif
#endif

#if defined(__riscv_zvmatch) || defined(ZVMATCH_SVE2)
static const uint8_t digit_keys[16] = {
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', '0', '0', '0', '0', '0', '0',
};
#endif

uint64_t sonic_decimal(const uint8_t *input, size_t count, size_t *consumed) {
  size_t limit = count < 19 ? count : 19;
  size_t digits = 0;
#ifdef __riscv_vector
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
  const uintptr_t low = load_byte_keys(digit_keys);
  const uintptr_t high = load_byte_keys(digit_keys + 8);
#else
  vuint8m1_t key_group = load_u8_keyblock(digit_keys);
  __atomic_signal_fence(__ATOMIC_SEQ_CST);
#endif
#endif
  while (digits < limit) {
    size_t vl = rvv_setvl_e8(limit - digits);
    rvv_u8_t bytes = rvv_load_u8(input + digits, vl);
#ifdef __riscv_zvmatch
#ifdef ZVMATCH_VX_ONLY
    rvv_mask8_t low_matches = rvv_match_vx_u8(bytes, low, vl);
    rvv_mask8_t high_matches = rvv_match_vx_u8(bytes, high, vl);
    rvv_mask8_t nondigit = rvv_mask_nor8(low_matches, high_matches, vl);
#else
    rvv_mask8_t is_digit = rvv_match_vs_u8(bytes, key_group, vl);
    rvv_mask8_t nondigit = rvv_mask_not8(is_digit, vl);
#endif
#else
    rvv_u8_t values = rvv_sub_vx_u8(bytes, '0', vl);
    rvv_mask8_t nondigit = rvv_cmpgtu_vx_u8(values, 9, vl);
#endif
    long first = rvv_mask_first8(nondigit, vl);
    if (first >= 0) {
      digits += (size_t)first;
      break;
    }
    digits += vl;
  }
#elif defined(ZVMATCH_SVE2)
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
