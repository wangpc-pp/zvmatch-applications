#ifndef ZVMATCH_TOKENIZER_ASCII_KEYS_H
#define ZVMATCH_TOKENIZER_ASCII_KEYS_H

#include <stddef.h>
#include <stdint.h>

static const uint8_t tokenizer_ascii_keys[] = {
    '\t', '\n', '\v', '\f', '\r', ' ', '!', '"', '#', '$', '%', '&', '\'',
    '(',  ')',  '*',  '+',  ',',  '-', '.', '/', ':', ';', '<', '=', '>',
    '?',  '@',  '[',  '\\', ']',  '^', '_', '`', '{', '|', '}', '~',
};
static const size_t tokenizer_ascii_key_count =
    sizeof(tokenizer_ascii_keys) / sizeof(tokenizer_ascii_keys[0]);

#endif
