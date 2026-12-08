#include "fixtures.h"

#include <string.h>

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
