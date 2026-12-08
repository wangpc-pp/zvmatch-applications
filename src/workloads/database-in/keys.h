#ifndef ZVMATCH_DATABASE_IN_KEYS_H
#define ZVMATCH_DATABASE_IN_KEYS_H

#include <stddef.h>
#include <stdint.h>

static const uint16_t database_keys[] = {
    UINT16_C(7),     UINT16_C(42),    UINT16_C(99),    UINT16_C(256),
    UINT16_C(1024),  UINT16_C(4096),  UINT16_C(8191),  UINT16_C(12345),
    UINT16_C(16384), UINT16_C(32767), UINT16_C(49152), UINT16_C(65521),
};
static const size_t database_key_count =
    sizeof(database_keys) / sizeof(database_keys[0]);

#endif
