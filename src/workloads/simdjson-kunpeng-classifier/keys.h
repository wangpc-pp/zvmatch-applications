#ifndef ZVMATCH_SIMDJSON_KUNPENG_CLASSIFIER_KEYS_H
#define ZVMATCH_SIMDJSON_KUNPENG_CLASSIFIER_KEYS_H

#include <stdint.h>

static const uint8_t structural_keys[8] = {'{', '}', '[', ']',
                                           ',', ':', '{', '{'};
static const uint8_t whitespace_keys[4] = {' ', '\t', '\r', '\n'};

#endif
