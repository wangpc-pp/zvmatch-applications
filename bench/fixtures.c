#include "fixtures.h"

#include <string.h>

#include "applications.h"

void repeat_text(uint8_t *input, size_t count, const char *sample) {
  size_t length = strlen(sample);
  for (size_t i = 0; i < count;) {
    size_t chunk = count - i < length ? count - i : length;
    memcpy(input + i, sample, chunk);
    i += chunk;
  }
}

void fill_json(uint8_t *input, size_t count) {
  repeat_text(input, count,
              "{\n\t\"keys\": [8, 16], \"value\": \"quote: \\\"\"}\r\n");
}

void fill_halfwords(uint16_t *input, size_t count, const uint16_t *keys,
                    size_t key_count) {
  uint32_t random = UINT32_C(0x13579bdf);
  for (size_t i = 0; i < count; ++i)
    input[i] = i % 17 == 0 ? keys[i / 17 % key_count] : next_random(&random);
}

void fill_whitespace(uint8_t *input, size_t count) {
  for (size_t i = 0; i < count; ++i)
    input[i] = json_whitespace_keys[i % 4];
  input[count / 2] = '{';
}

void fill_stl_bytes(uint8_t *input, size_t count, uint8_t *keys,
                    size_t key_count) {
  for (size_t i = 0; i < key_count; ++i)
    keys[i] = 0xc0 + i;
  for (size_t i = 0; i < count; ++i)
    input[i] = i % 128;
  input[count / 2] = keys[key_count - 1];
}

void fill_tags(uint8_t *tags, size_t count) {
  for (size_t i = 0; i < count; ++i)
    tags[i] = 1 + i;
  tags[count] = 0x5d; // An inactive lane also has this tag.
}

void fill_intersection(uint16_t *a, size_t a_count, uint16_t *b, size_t b_count,
                       size_t hits) {
  // Spread exactly hits shared IDs across the two sorted, unique sets.
  for (size_t i = 0; i < b_count; ++i)
    b[i] = 2 * i;
  for (size_t i = 0; i < a_count; ++i) {
    size_t index = i * b_count / a_count;
    bool match = (i + 1) * hits / a_count != i * hits / a_count;
    a[i] = 2 * index + !match;
  }
}

void fill_arm_search(uint8_t *input, size_t count, uint8_t keys[8],
                     bool include_hits) {
  uint32_t random = UINT32_C(0xaabbccdd);
  for (size_t i = 0; i < 8; ++i)
    keys[i] = 0xc0 + i;
  for (size_t i = 0; i < count; ++i)
    input[i] = i % 100 == 99 && include_hits ? keys[i % 8]
                                             : next_random(&random) & 0x7f;
}
