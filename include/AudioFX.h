#pragma once
#include "types.h"

class AudioEffect;
class AudioSource;

/** The sounds of the game, in one table. An entry without a name ends a group; its id stands for the whole group. */
namespace AudioFX {
enum ID { ID_0, MENU = 0x1b };   /* MENU stands for a group of sounds */

struct Sample {
    int id;
    const char* name;
    AudioEffect* effect;
};

extern Sample g_samples[123];

void Load(ID group);
void Release(ID group);
AudioSource* Play(ID id, float pitch, float gain, bool loop, bool highPriority);
}
