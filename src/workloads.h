#ifndef ZVMATCH_WORKLOADS_H
#define ZVMATCH_WORKLOADS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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
