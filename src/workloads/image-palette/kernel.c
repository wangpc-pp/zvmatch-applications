#include "classification.h"
#include "keys.h"
#include "workloads.h"

void image_palette_membership(const uint8_t *input, uint8_t *output,
                              size_t count) {
  classify_u8(input, output, count, palette_keys, palette_key_count);
}
