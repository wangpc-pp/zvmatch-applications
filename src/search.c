#include "applications.h"
#include "workloads.h"

#ifdef __riscv_vector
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
#else
  for (size_t i = 0; i < count; ++i)
    for (size_t k = 0; k < key_count; ++k)
      if (input[i] == keys[k])
        return i;
#endif
  return count;
}

size_t json_skip_whitespace(const uint8_t *input, size_t count) {
  return search_u8(input, count, json_whitespace_keys, 4, FIRST_NOT_OF);
}

size_t json_find_quote_or_escape(const uint8_t *input, size_t count) {
  return search_u8(input, count, json_quote_escape_keys, 2, FIRST_OF_TWO);
}

bool arm_any_of_u8(const uint8_t *input, size_t count, const uint8_t keys[8]) {
  return search_u8(input, count, keys, 8, ANY_OF) != count;
}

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

#ifdef __riscv_vector
static vbool8_t tag_matches(const uint8_t *tags, size_t vl, uint8_t tag) {
#if defined(ZVMATCH_VS_ONLY) || defined(ZVMATCH_VX_ONLY)
  zvmatch_u8_keys_t key = prepare_u8_keys(&tag, 1);
  vuint8m1_t values = __riscv_vle8_v_u8m1(tags, vl);
  return match_u8m1(values, key, vl);
#else
  vuint8m1_t values = __riscv_vle8_v_u8m1(tags, vl);
  return __riscv_vmseq_vx_u8m1_b8(values, tag, vl);
#endif
}
#endif

size_t hash_tag_first(const uint8_t *tags, size_t count, uint8_t tag) {
#ifdef __riscv_vector
  size_t vl = __riscv_vsetvl_e8m1(count);
  vbool8_t mask = tag_matches(tags, vl, tag);
  long first = __riscv_vfirst_m_b8(mask, vl);
  if (first >= 0)
    return (size_t)first;
#else
  for (size_t i = 0; i < count; ++i)
    if (tags[i] == tag)
      return i;
#endif
  return count;
}

size_t hash_tag_candidate(const uint8_t *tags, const uint32_t *keys,
                          size_t count, uint8_t tag, uint32_t key) {
#ifdef __riscv_vector
  size_t vl = __riscv_vsetvl_e8m1(count);
  vbool8_t mask = tag_matches(tags, vl, tag);
  for (long first = __riscv_vfirst_m_b8(mask, vl); first >= 0;
       first = __riscv_vfirst_m_b8(mask, vl)) {
    if (keys[first] == key)
      return (size_t)first;
    vbool8_t lowest = __riscv_vmsof_m_b8(mask, vl);
    mask = __riscv_vmandn_mm_b8(mask, lowest, vl);
  }
#else
  for (size_t i = 0; i < count; ++i)
    if (tags[i] == tag && keys[i] == key)
      return i;
#endif
  return count;
}
