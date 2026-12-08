#ifndef ZVMATCH_WORKLOADS_H
#define ZVMATCH_WORKLOADS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
  JSON_CLASS_STRUCTURAL = 1,
  JSON_CLASS_WHITESPACE = 2,
  JSON_CLASS_QUOTE_OR_ESCAPE = 4,
};

extern const uint8_t tokenizer_ascii_keys[];
extern const size_t tokenizer_ascii_key_count;
extern const uint16_t tokenizer_whitespace_keys[];
extern const size_t tokenizer_whitespace_key_count;
extern const uint8_t tokenizer_split_keys[8];
extern const uint8_t csv_keys[8];
extern const uint8_t json_structural_keys[8];
extern const uint8_t json_whitespace_keys[8];
extern const uint8_t json_quote_escape_keys[8];
extern const uint8_t http_delimiter_keys[8];
extern const uint16_t database_keys[];
extern const size_t database_key_count;
extern const uint8_t palette_keys[];
extern const size_t palette_key_count;
extern const uint16_t network_port_keys[4];

static inline const char *implementation_name(void) {
#ifdef ZVMATCH_VX_ONLY
  return "RVV + Zvmatch (.vx only)";
#elif defined(ZVMATCH_VS_ONLY)
  return "RVV + Zvmatch (.vs only)";
#elif defined(__riscv_zvmatch)
  return "RVV + Zvmatch";
#elif defined(__riscv_vector)
  return "RVV without Zvmatch";
#elif defined(ZVMATCH_NEON)
  return "AArch64 NEON";
#elif defined(ZVMATCH_SVE2)
  return "AArch64 SVE2";
#else
  return "scalar C reference";
#endif
}

void tokenizer_bert_ascii_boundaries(const uint8_t *input, uint8_t *output,
                                     size_t count);
void tokenizer_unicode_whitespace(const uint16_t *input, uint16_t *output,
                                  size_t count);
void tokenizer_split_bytes(const uint8_t *input, uint8_t *output, size_t count);
void csv_delimiter_mask(const uint8_t *input, uint8_t *output, size_t count);
void json_classify(const uint8_t *input, uint8_t *output, size_t count);
void http_delimiter_mask(const uint8_t *input, uint8_t *output, size_t count);
void database_u16_membership(const uint16_t *input, uint16_t *output,
                             size_t count);
void image_palette_membership(const uint8_t *input, uint8_t *output,
                              size_t count);
void network_port_membership(const uint16_t *input, uint16_t *output,
                             size_t count);

// Searches return count when the input has no qualifying element.
// The STL kernels handle up to 16 byte keys or eight halfword keys.
size_t stl_find_first_u8(const uint8_t *input, size_t count,
                         const uint8_t *keys, size_t key_count);
size_t stl_find_first_u16(const uint16_t *input, size_t count,
                          const uint16_t *keys, size_t key_count);
size_t json_skip_whitespace(const uint8_t *input, size_t count);
size_t json_find_quote_or_escape(const uint8_t *input, size_t count);
bool arm_any_of_u8(const uint8_t *input, size_t count, const uint8_t keys[8]);

// Convert up to 19 leading ASCII digits and report how many were consumed.
uint64_t sonic_decimal(const uint8_t *input, size_t count, size_t *consumed);

// Output bit i % 8 of byte i / 8 corresponds to input byte i. Each output
// has ceil(count / 8) bytes and unused high bits of the last byte are zero.
void simdjson_stage1(const uint8_t *input, size_t count, uint8_t *operators,
                     uint8_t *whitespace);
void kunpeng_classifier(const uint8_t *input, size_t count, uint8_t *operators,
                        uint8_t *whitespace);
void kunpeng_string_masks(const uint8_t *input, size_t count, uint8_t *quotes,
                          uint8_t *backslashes);
void lemire_classifier(const uint8_t *input, size_t count, uint8_t *operators,
                       uint8_t *whitespace);

// Tag groups have at most 16 active slots. F14 can reject tag collisions by
// comparing the full key and continuing with the next matching tag.
size_t hash_tag_first(const uint8_t *tags, size_t count, uint8_t tag);
size_t hash_tag_candidate(const uint8_t *tags, const uint32_t *keys,
                          size_t count, uint8_t tag, uint32_t key);

// Both inputs are sorted, unique sets.
size_t intersect_u16(const uint16_t *a, size_t a_count, const uint16_t *b,
                     size_t b_count);

#endif
