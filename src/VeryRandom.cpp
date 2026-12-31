#include "VeryRandom.h"

#include "Resource.h"

/** The game's random number generator: the same Mersenne Twister (MT19937) as in Pak.h, with a single shared state. */
namespace VeryRandom {

static bool g_initialised;
static u32 g_seed;
static u32 g_state[624];
static int g_index = 625;

void InitMersenneTwister(u32 seed) {
    g_seed = seed;
    g_state[0] = seed;
    for (g_index = 1; g_index < 624; g_index++)
        g_state[g_index] = 0x6c078965 * (g_state[g_index - 1] ^ (g_state[g_index - 1] >> 30)) + g_index;
    g_initialised = true;
}

/** Seeds it with the clock. */
void Initialise() { InitMersenneTwister((u32)Resource::GetTime()); }

u32 Get() {
    static const u32 mag01[2] = {0, 0x9908b0df};
    if (!g_initialised)
        Initialise();
    u32 y;
    if (g_index >= 624) {
        int k;
        for (k = 0; k < 624 - 397; k++) {
            y = (g_state[k] & 0x80000000) | (g_state[k + 1] & 0x7fffffff);
            g_state[k] = g_state[k + 397] ^ (y >> 1) ^ mag01[y & 1];
        }
        for (; k < 623; k++) {
            y = (g_state[k] & 0x80000000) | (g_state[k + 1] & 0x7fffffff);
            g_state[k] = g_state[k + (397 - 624)] ^ (y >> 1) ^ mag01[y & 1];
        }
        y = (g_state[623] & 0x80000000) | (g_state[0] & 0x7fffffff);
        g_state[623] = g_state[396] ^ (y >> 1) ^ mag01[y & 1];
        g_index = 0;
    }
    y = g_state[g_index++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680;
    y ^= (y << 15) & 0xefc60000;
    y ^= y >> 18;
    return y;
}

}  // namespace VeryRandom
