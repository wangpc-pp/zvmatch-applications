#include "classification.h"
#include "keys.h"
#include "workloads.h"

void database_u16_membership(const uint16_t *input, uint16_t *output,
                             size_t count) {
  classify_u16(input, output, count, database_keys, database_key_count);
}
