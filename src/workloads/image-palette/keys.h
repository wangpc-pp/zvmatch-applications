#ifndef ZVMATCH_IMAGE_PALETTE_KEYS_H
#define ZVMATCH_IMAGE_PALETTE_KEYS_H

#include <stddef.h>
#include <stdint.h>

static const uint8_t palette_keys[] = {
    UINT8_C(0x00), UINT8_C(0x12), UINT8_C(0x24), UINT8_C(0x36),
    UINT8_C(0x48), UINT8_C(0x5a), UINT8_C(0x6c), UINT8_C(0x7e),
    UINT8_C(0x80), UINT8_C(0x92), UINT8_C(0xa4), UINT8_C(0xb6),
    UINT8_C(0xc8), UINT8_C(0xda), UINT8_C(0xec), UINT8_C(0xfe),
};
static const size_t palette_key_count =
    sizeof(palette_keys) / sizeof(palette_keys[0]);

#endif
