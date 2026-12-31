#pragma once
#include "types.h"

/** The game's random number generator, a Mersenne Twister. */
namespace VeryRandom {
u32 Get();
void Initialise();
void InitMersenneTwister(u32 seed);

/** A random number from low to high. */
inline float GetRange(float low, float high) { return (float)(Get() & 0x7fff) * (1.0f / 32767.0f) * (high - low) + low; }

inline u32 Get32() {
    u32 low = Get();
    return (low & 0xffff) | (Get() << 16);
}
}
