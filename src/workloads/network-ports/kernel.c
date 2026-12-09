#include "classification.h"
#include "keys.h"
#include "workloads.h"

void network_port_membership(const uint16_t *input, uint16_t *output,
                             size_t count) {
  classify_u16(input, output, count, network_port_keys, 4);
}
