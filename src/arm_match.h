#ifndef ZVMATCH_ARM_MATCH_H
#define ZVMATCH_ARM_MATCH_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef ZVMATCH_SVE2

#include <arm_sve.h>

// MATCH compares within each 128-bit segment. Replicate the padded key
// block across all segments so active queries see the same key set.
static inline svuint8_t sve_keys_u8(const uint8_t *keys, size_t count) {
  if (count >= 16)
    return svld1rq_u8(svptrue_b8(), keys);
  uint8_t block[16];
  memset(block, keys[0], sizeof(block));
  memcpy(block, keys, count);
  return svld1rq_u8(svptrue_b8(), block);
}

static inline svuint16_t sve_keys_u16(const uint16_t *keys, size_t count) {
  if (count >= 8)
    return svld1rq_u16(svptrue_b16(), keys);
  uint16_t block[8];
  for (size_t i = 0; i < 8; ++i)
    block[i] = keys[i < count ? i : 0];
  return svld1rq_u16(svptrue_b16(), block);
}

static inline size_t sve_first_u8(svbool_t active, svbool_t hits) {
  return svcntp_b8(active, svbrkb_z(active, hits));
}

static inline size_t sve_first_u16(svbool_t active, svbool_t hits) {
  return svcntp_b16(active, svbrkb_z(active, hits));
}

// The largest byte set has 38 keys, requiring three 128-bit blocks.
static inline void arm_classify_u8(const uint8_t *input, uint8_t *output,
                                   size_t count, const uint8_t *keys,
                                   size_t key_count) {
  svuint8_t key0 = sve_keys_u8(keys, key_count);
  svuint8_t key1 = key0;
  svuint8_t key2 = key0;
  if (key_count > 16)
    key1 = sve_keys_u8(keys + 16, key_count - 16);
  if (key_count > 32)
    key2 = sve_keys_u8(keys + 32, key_count - 32);

  for (size_t i = 0; i < count; i += svcntb()) {
    svbool_t active = svwhilelt_b8(i, count);
    svuint8_t values = svld1_u8(active, input + i);
    svbool_t hits = svmatch_u8(active, values, key0);
    if (key_count > 16)
      hits = svorr_b_z(active, hits, svmatch_u8(active, values, key1));
    if (key_count > 32)
      hits = svorr_b_z(active, hits, svmatch_u8(active, values, key2));
    svst1_u8(active, output + i, svdup_n_u8_z(hits, 1));
  }
}

// The largest halfword set has 25 keys, requiring four 128-bit blocks.
static inline void arm_classify_u16(const uint16_t *input, uint16_t *output,
                                    size_t count, const uint16_t *keys,
                                    size_t key_count) {
  svuint16_t key0 = sve_keys_u16(keys, key_count);
  svuint16_t key1 = key0;
  svuint16_t key2 = key0;
  svuint16_t key3 = key0;
  if (key_count > 8)
    key1 = sve_keys_u16(keys + 8, key_count - 8);
  if (key_count > 16)
    key2 = sve_keys_u16(keys + 16, key_count - 16);
  if (key_count > 24)
    key3 = sve_keys_u16(keys + 24, key_count - 24);

  for (size_t i = 0; i < count; i += svcnth()) {
    svbool_t active = svwhilelt_b16(i, count);
    svuint16_t values = svld1_u16(active, input + i);
    svbool_t hits = svmatch_u16(active, values, key0);
    if (key_count > 8)
      hits = svorr_b_z(active, hits, svmatch_u16(active, values, key1));
    if (key_count > 16)
      hits = svorr_b_z(active, hits, svmatch_u16(active, values, key2));
    if (key_count > 24)
      hits = svorr_b_z(active, hits, svmatch_u16(active, values, key3));
    svst1_u16(active, output + i, svdup_n_u16_z(hits, 1));
  }
}

#elif defined(ZVMATCH_NEON)

#include <arm_neon.h>

static inline uint8x16_t neon_load_u8(const uint8_t *input, size_t lanes) {
  if (lanes == 16)
    return vld1q_u8(input);
  uint8_t tail[16] = {0};
  memcpy(tail, input, lanes);
  return vld1q_u8(tail);
}

static inline uint16x8_t neon_load_u16(const uint16_t *input, size_t lanes) {
  if (lanes == 8)
    return vld1q_u16(input);
  uint16_t tail[8] = {0};
  memcpy(tail, input, lanes * sizeof(input[0]));
  return vld1q_u16(tail);
}

static inline uint8x16_t neon_match_u8(uint8x16_t values, const uint8_t *keys,
                                       size_t key_count) {
  uint8x16_t hits = vceqq_u8(values, vdupq_n_u8(keys[0]));
  for (size_t i = 1; i < key_count; ++i)
    hits = vorrq_u8(hits, vceqq_u8(values, vdupq_n_u8(keys[i])));
  return hits;
}

static inline uint16x8_t neon_match_u16(uint16x8_t values, const uint16_t *keys,
                                        size_t key_count) {
  uint16x8_t hits = vceqq_u16(values, vdupq_n_u16(keys[0]));
  for (size_t i = 1; i < key_count; ++i)
    hits = vorrq_u16(hits, vceqq_u16(values, vdupq_n_u16(keys[i])));
  return hits;
}

// NEON comparison masks have all bits set in each matching lane.
static inline unsigned neon_bits_u8(uint8x16_t hits, size_t lanes) {
  static const uint8_t weights[] = {1, 2, 4, 8, 16, 32, 64, 128};
  uint8x8_t bits = vld1_u8(weights);
  unsigned lo = vaddv_u8(vand_u8(vget_low_u8(hits), bits));
  unsigned hi = vaddv_u8(vand_u8(vget_high_u8(hits), bits));
  return (lo | (hi << 8)) & ((1u << lanes) - 1);
}

static inline unsigned neon_bits_u16(uint16x8_t hits, size_t lanes) {
  static const uint8_t weights[] = {1, 2, 4, 8, 16, 32, 64, 128};
  unsigned bits = vaddv_u8(vand_u8(vmovn_u16(hits), vld1_u8(weights)));
  return bits & ((1u << lanes) - 1);
}

static inline void arm_classify_u8(const uint8_t *input, uint8_t *output,
                                   size_t count, const uint8_t *keys,
                                   size_t key_count) {
  while (count >= 16) {
    uint8x16_t hits = neon_match_u8(vld1q_u8(input), keys, key_count);
    vst1q_u8(output, vshrq_n_u8(hits, 7));
    input += 16;
    output += 16;
    count -= 16;
  }
  if (count) {
    uint8_t tail[16];
    uint8x16_t hits =
        neon_match_u8(neon_load_u8(input, count), keys, key_count);
    vst1q_u8(tail, vshrq_n_u8(hits, 7));
    memcpy(output, tail, count);
  }
}

static inline void arm_classify_u16(const uint16_t *input, uint16_t *output,
                                    size_t count, const uint16_t *keys,
                                    size_t key_count) {
  while (count >= 8) {
    uint16x8_t hits = neon_match_u16(vld1q_u16(input), keys, key_count);
    vst1q_u16(output, vshrq_n_u16(hits, 15));
    input += 8;
    output += 8;
    count -= 8;
  }
  if (count) {
    uint16_t tail[8];
    uint16x8_t hits =
        neon_match_u16(neon_load_u16(input, count), keys, key_count);
    vst1q_u16(tail, vshrq_n_u16(hits, 15));
    memcpy(output, tail, count * sizeof(output[0]));
  }
}

#endif

#endif
