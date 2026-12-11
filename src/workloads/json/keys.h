#ifndef ZVMATCH_JSON_KEYS_H
#define ZVMATCH_JSON_KEYS_H

#include <stdint.h>

static const uint8_t json_structural_keys[16] = {
    '{', '}', '[', ']', ',', ':', '{', '{',
    '{', '{', '{', '{', '{', '{', '{', '{',
};

static const uint8_t json_whitespace_keys[16] = {
    ' ', '\t', '\r', '\n', ' ', ' ', ' ', ' ',
    ' ', ' ',  ' ',  ' ',  ' ', ' ', ' ', ' ',
};

static const uint8_t json_quote_escape_keys[16] = {
    '"', '\\', '"', '"', '"', '"', '"', '"',
    '"', '"',  '"', '"', '"', '"', '"', '"',
};

#endif
