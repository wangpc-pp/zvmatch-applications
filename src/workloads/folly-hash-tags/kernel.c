#include "workloads.h"

#if defined(ZVMATCH_NEON) || defined(ZVMATCH_SVE2)
#include "arm_match.h"
#elif defined(__riscv_vector)
#include "rvv_query.h"
#ifdef __riscv_zvmatch
#include "zvmatch_keys.h"
#endif
#endif

#ifdef __riscv_vector
static rvv_mask8_t tag_matches(const uint8_t *tags, size_t vl, uint8_t tag) {
  rvv_u8_t values = rvv_load_u8(tags, vl);
#ifdef ZVMATCH_VX_ONLY
  return rvv_match_vx_u8(values, splat_byte_key(tag), vl);
#elif defined(__riscv_zvmatch)
  vuint8m1_t key = load_u8_keyset(&tag, 1);
  return rvv_match_vs_u8(values, key, vl);
#else
  return rvv_cmpeq_vx_u8(values, tag, vl);
#endif
}
#elif defined(ZVMATCH_SVE2)
static svbool_t tag_matches(const uint8_t *tags, svbool_t active, uint8_t tag) {
  return svmatch_u8(active, svld1_u8(active, tags), svdup_n_u8(tag));
}
#elif defined(ZVMATCH_NEON)
static unsigned tag_matches(const uint8_t *tags, size_t count, uint8_t tag) {
  if (count == 0)
    return 0;
  uint8x16_t values = neon_load_u8(tags, count);
  return neon_bits_u8(vceqq_u8(values, vdupq_n_u8(tag)), count);
}
#endif

size_t hash_tag_first(const uint8_t *tags, size_t count, uint8_t tag) {
#ifdef __riscv_vector
  size_t vl = rvv_setvl_e8(count);
  rvv_mask8_t mask = tag_matches(tags, vl, tag);
  long first = rvv_mask_first8(mask, vl);
  if (first >= 0)
    return (size_t)first;
#elif defined(ZVMATCH_SVE2)
  svbool_t active = svwhilelt_b8((size_t)0, count);
  return sve_first_u8(active, tag_matches(tags, active, tag));
#elif defined(ZVMATCH_NEON)
  unsigned mask = tag_matches(tags, count, tag);
  if (mask)
    return (size_t)__builtin_ctz(mask);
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
  size_t vl = rvv_setvl_e8(count);
  rvv_mask8_t mask = tag_matches(tags, vl, tag);
  for (long first = rvv_mask_first8(mask, vl); first >= 0;
       first = rvv_mask_first8(mask, vl)) {
    if (keys[first] == key)
      return (size_t)first;
    rvv_mask8_t lowest = rvv_mask_sof8(mask, vl);
    mask = rvv_mask_andn8(mask, lowest, vl);
  }
#elif defined(ZVMATCH_SVE2)
  svbool_t active = svwhilelt_b8((size_t)0, count);
  svbool_t hits = tag_matches(tags, active, tag);
  while (svptest_any(active, hits)) {
    size_t first = sve_first_u8(active, hits);
    if (keys[first] == key)
      return first;
    svbool_t through_first = svbrka_z(active, hits);
    hits = svbic_b_z(active, hits, through_first);
  }
#elif defined(ZVMATCH_NEON)
  for (unsigned mask = tag_matches(tags, count, tag); mask; mask &= mask - 1) {
    size_t first = (size_t)__builtin_ctz(mask);
    if (keys[first] == key)
      return first;
  }
#else
  for (size_t i = 0; i < count; ++i)
    if (tags[i] == tag && keys[i] == key)
      return i;
#endif
  return count;
}
