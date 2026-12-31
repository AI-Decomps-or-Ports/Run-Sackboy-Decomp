#pragma once
#include <ctype.h>
#include "types.h"

/* Every hash function carries its own copy of the table, built when it is first needed.
 * ORIGINAL BEHAVIOR: the shifts are signed, so the results are not the standard CRC-32. */
static inline void MakeCrcTable(int* table) {
    for (int i = 0; i < 256; i++) {
        int value = i;
        for (int bit = 0; bit < 8; bit++)
            value = (value >> 1) ^ (-(value & 1) & 0xedb88320);
        table[i] = value;
    }
}

inline u32 Crc32(const u8* data, u32 size) {
    static int table[256];
    if (table[1] == 0)
        MakeCrcTable(table);
    u32 crc = 0xffffffff;
    while (size--)
        crc = (crc >> 8) ^ table[(*data++ ^ crc) & 0xff];
    return ~crc;
}

/** Hash of a text as it is; unlike StringCrc32, upper and lower case differ. */
inline u32 StringCrcRaw32(const char* text) {
    static int table[256];
    if (table[1] == 0)
        MakeCrcTable(table);
    u32 crc = 0xffffffff;
    while (*text)
        crc = (crc >> 8) ^ table[(crc ^ *text++) & 0xff];
    return ~crc;
}

/** Hash of a name: lower case, with '/' for '\'. */
inline __attribute__((used)) u32 StringCrc32(const char* text) {
    static int table[256];
    if (table[1] == 0) {
        for (int i = 0; i < 256; i++) {
            int value = i;
            for (int bit = 0; bit < 8; bit++)
                value = (-(value & 1) & 0xedb88320) ^ (value >> 1);
            table[i] = value;
        }
    }
    u32 crc = 0xffffffff;
    while (*text) {
        int c = tolower(*text++);
        if (c == '\\')
            c = '/';
        crc = (crc >> 8) ^ table[(crc ^ c) & 0xff];
    }
    return ~crc;
}
