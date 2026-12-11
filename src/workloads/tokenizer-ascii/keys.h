#ifndef ZVMATCH_TOKENIZER_ASCII_KEYS_H
#define ZVMATCH_TOKENIZER_ASCII_KEYS_H

#include <stddef.h>
#include <stdint.h>

enum { tokenizer_ascii_key_count = 38 };
static const uint8_t tokenizer_ascii_keys[48] = {
    '\t', '\n', '\v', '\f', '\r', ' ',  '!',  '"',  '#',  '$',  '%',  '&',
    '\'', '(',  ')',  '*',  '+',  ',',  '-',  '.',  '/',  ':',  ';',  '<',
    '=',  '>',  '?',  '@',  '[',  '\\', ']',  '^',  '_',  '`',  '{',  '|',
    '}',  '~',  '\t', '\t', '\t', '\t', '\t', '\t', '\t', '\t', '\t', '\t',
};

#endif
