#include <stdio.h>
#include <string.h>

#include "AnimBlend.h"
#include "AsyncFile.h"
#include "Crc.h"
#include "Resource.h"

/* The clips by name, and which of them start again at their end. The number of a clip is its place here. */
const char* g_clipNames[ANIM_CLIP_COUNT] = {
    "idle", "idle_twist", "idle_fail", "idle_celebrate", "start_loop", "start", "walk_fast", "walk_fast_v2",
    "walk_fast_full", "sticky_run", "walk_dash", "air_dash", "glide_dash", "glide_forward_loop", "jump_walk",
    "jump_loop", "jetpack_idle", "jetpack_thrust", "jetpack_swoop_in", "jetpack_swoop_out", "power_up_glide",
    "power_up_magnet", "power_up_jetpack", "jump_somersault", "barrel_brake", "ride_crouch", "bounce_forward_loop",
    "bounce_backward_loop", "spin_horiz", "spin_vert", "death_electrocute", "death_explosion", "death_spikes",
    "death_generic", "death_neg", "respawn", "headstart", "spawngate_openclose", "move_a_b", "move_b_a",
    "bobles_look_up", "bobles_look_back", "bobles_look_loop", "heart_look_up", "heart_look_back", "heart_look_loop",
    "new_idle", "new_idle_fidget", "new_idle_shift_feet", "poppit_look_up", "poppit_look_loop", "poppit_look_back",
    "poppit_new_win", "poppit_new_fail", "new_shakeoff", "costume_hourse_rider", "costume_princess",
    "costume_american", "costume_yeti", "costume_unikorn", "costume_kangeru", "costume_mayan", "costume_crock",
    "costume_aviator", "costume_santa", "costume_owl", "new_body", "upgrade_gilde", "upgrade_jetpack",
    "upgrade_magnet", "gamestart", "roar", "chase", "intro", "kill", "open", "reset", "suck", "chest_wood_enter",
    "chest_wood_open", "chest_wood_idle", "chest_gold_enter", "chest_gold_open", "chest_gold_idle", "start_stickers",
    "confetti_explosion", "confetti_smoke", "confetti_burst", "confetti_foil", "fireworks02", "godrays01_idle",
    "godrays01_open", "prize_bubbles", "prize_heart", "prize_freebie", "prize_stickers", "prize_special",
    "prize_token", "prize_wolf", "boardfacebook_enter", "boardfacebook_idle", 0
};
bool g_clipLoops[ANIM_CLIP_COUNT] = {
    true, false, true, true, true, false, true, true, true, true, true, true, true, true, false, true, true, true,
    false, false, false, false, false, false, false, true, true, true, true, true, true, false, false, false, false,
    false, false, false, false, false, false, false, true, false, false, true, true, false, false, false, true, false,
    false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, false,
    false, false, false, true, true, true, true, true, true, true, false, false, true, false, false, true, false,
    false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, true,
    false
};
u32 g_clipNameHashes[101];

/** Start of a "binframes" file. After it come the clips, the hashes of their names, the hashes of the names of the bones, and
 *  the frames: all bones of the first one, then all bones of the next. */
struct AnimFileHeader {
    u32 unknown0;
    int frameCount;
    int boneCount;
    int clipCount;
};

/** Fills the animations of a model from the contents of a file. */
void InitAnimClip(AnimData& data, const char* file) {
    if (data.bones) {
        for (int i = 0; i < data.boneCount; i++) {
            delete[] data.bones[i].frames;
            data.bones[i].frames = 0;
        }
        delete[] data.bones;
        data.bones = 0;
    }
    data.frameCount = 0;
    data.boneCount = 0;
    if (!file)
        return;

    const AnimFileHeader* header = (const AnimFileHeader*)file;
    int frameCount = header->frameCount;
    int boneCount = header->boneCount;
    int clipCount = header->clipCount;
    data.frameCount = frameCount;
    data.boneCount = boneCount;
    u32 position = sizeof(AnimFileHeader);
    const AnimClip* clips = (const AnimClip*)(file + position);
    position += clipCount * sizeof(AnimClip);
    const u32* clipHashes = (const u32*)(file + position);
    position += clipCount * sizeof(u32);
    const u32* boneHashes = (const u32*)(file + position);
    position += boneCount * sizeof(u32);
    const BoneFrame* frames = (const BoneFrame*)(file + position);

    for (int i = 0; i < header->clipCount; i++) {
        for (int j = 0; j < 101; j++) {
            if (clipHashes[i] == g_clipNameHashes[j]) {
                data.clips[j] = clips[i];
                data.clips[j].loops = g_clipLoops[j];
                break;
            }
        }
    }

    data.bones = new AnimBone[data.boneCount];
    for (int i = 0; i < data.boneCount; i++) {
        data.bones[i].frames = new BoneFrame[data.frameCount];
        data.bones[i].hash = boneHashes[i];
        for (int j = 0; j < data.frameCount; j++)
            data.bones[i].frames[j] = frames[j * data.boneCount + i];
    }
}

/** Loads the animations of a model at once, or asks for them and returns the number of the request. */
int LoadAnimClip(AnimData& data, const char* path, AsyncFile::Priority priority) {
    static bool hashesReady = false;
    if (!hashesReady) {
        hashesReady = true;
        int i = 0;
        do {
            g_clipNameHashes[i] = StringCrc32(g_clipNames[i]);
            i++;
        } while (i < 101);
    }
    if (data.bones) {
        delete[] data.bones;
        data.bones = 0;
    }
    memset(&data, 0, sizeof(data));
    if (priority) {
        char name[256];
        sprintf(name, "%s.binframes", path);
        return Resource::RequestFile(name, 0, priority);
    }
    char* file = Resource::LoadFile(path, "binframes");
    if (file) {
        InitAnimClip(data, file);
        delete[] file;
    }
    return -1;
}
