#ifndef ZVMATCH_TOKENIZER_UNICODE_KEYS_H
#define ZVMATCH_TOKENIZER_UNICODE_KEYS_H

#include <stddef.h>
#include <stdint.h>

static const uint16_t tokenizer_whitespace_keys[] = {
    UINT16_C(0x0009), UINT16_C(0x000a), UINT16_C(0x000b), UINT16_C(0x000c),
    UINT16_C(0x000d), UINT16_C(0x0020), UINT16_C(0x0085), UINT16_C(0x00a0),
    UINT16_C(0x1680), UINT16_C(0x2000), UINT16_C(0x2001), UINT16_C(0x2002),
    UINT16_C(0x2003), UINT16_C(0x2004), UINT16_C(0x2005), UINT16_C(0x2006),
    UINT16_C(0x2007), UINT16_C(0x2008), UINT16_C(0x2009), UINT16_C(0x200a),
    UINT16_C(0x2028), UINT16_C(0x2029), UINT16_C(0x202f), UINT16_C(0x205f),
    UINT16_C(0x3000),
};
static const size_t tokenizer_whitespace_key_count =
    sizeof(tokenizer_whitespace_keys) / sizeof(tokenizer_whitespace_keys[0]);

#endif
