#pragma once
#include "Pak.h"
#include "types.h"

/** Scrambles save games. */
class Encrypt {
public:
    enum { KEY_SIZE = 2048 };

    static void MakeKey(u8* key, u32 seed) {
        Pak::MersenneState state;
        state.Seed(seed);
        for (int i = 0; i < KEY_SIZE; i++)
            key[i] = Pak::GetRand(state);
    }

    /** Each byte is mixed with a key and with the byte before it, first forwards and then backwards (not the first byte). */
    static inline void Process(u8* data, u32 size, u32 offset, bool decrypt) {
        static bool bGeneratedKey = false;
        static u8 key[KEY_SIZE];
        if (!bGeneratedKey) {
            bGeneratedKey = true;
            MakeKey(key, 0xd7cfae0b);
        }
        if (decrypt) {
            u8 last = 0xff;
            for (u32 i = size - 1; i != 0; i--) {
                u8 value = data[i];
                data[i] = value ^ last ^ key[(offset + size - i) % KEY_SIZE];
                last = value;
            }
            last = 0xff;
            for (u32 i = 0; i < size; i++) {
                u8 value = data[i];
                data[i] = value ^ last ^ key[(offset + i) % KEY_SIZE];
                last = value;
            }
        } else {
            u8 last = 0xff;
            for (u32 i = 0; i < size; i++) {
                last = data[i] ^ key[(offset + i) % KEY_SIZE] ^ last;
                data[i] = last;
            }
            last = 0xff;
            for (u32 i = size - 1; i != 0; i--) {
                last = data[i] ^ key[(offset + size - i) % KEY_SIZE] ^ last;
                data[i] = last;
            }
        }
    }
};
