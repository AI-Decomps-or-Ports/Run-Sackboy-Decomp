#pragma once
#include "types.h"

bool isLegalUTF8(const u8* source, int length);

/** Decodes a text into code points, closed by a zero. False if something in it is damaged; decoding stops there.
 *  strict: a surrogate is an error, and not replaced with U+FFFD. */
__attribute__((used)) inline bool UTF8toUTF32(const u8* source, u32* out, u32* outLength, bool strict, u32 maxLength) {
    /** Number of bytes that follow each first byte. */
    static const char trailingBytesForUTF8[256] = {
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
        2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5
    };
    /** What the marks in the upper bits add up to, by the number of following bytes. */
    static const u32 offsetsFromUTF8[6] = {0x00000000, 0x00003080, 0x000e2080, 0x03c82080, 0xfa082080, 0x82082080};

    bool succeeded = true;
    u32 length = 0;
    while (length < maxLength && *source) {
        u32 character = 0;
        int extra = trailingBytesForUTF8[*source];
        if (!isLegalUTF8(source, extra + 1)) {
            succeeded = false;
            break;
        }
        switch (extra) {
            case 5: character += *source++; character <<= 6;
            case 4: character += *source++; character <<= 6;
            case 3: character += *source++; character <<= 6;
            case 2: character += *source++; character <<= 6;
            case 1: character += *source++; character <<= 6;
            case 0: character += *source++;
        }
        character -= offsetsFromUTF8[extra];
        if (character <= 0x10ffff) {
            if (character >= 0xd800 && character <= 0xdfff) {
                if (strict) {
                    succeeded = false;
                    break;
                }
                out[length++] = 0xfffd;
            } else {
                out[length++] = character;
            }
        } else {
            succeeded = false;
            out[length++] = 0xfffd;
        }
    }
    out[length] = 0;
    if (outLength)
        *outLength = length;
    return succeeded;
}
