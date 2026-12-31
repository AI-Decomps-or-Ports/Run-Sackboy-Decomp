#include <stdio.h>
#include <string.h>

#include "AnimBlend.h"
#include "AsyncFile.h"
#include "Crc.h"
#include "Resource.h"

extern const char* g_clipNames[ANIM_CLIP_COUNT];
extern bool g_clipLoops[ANIM_CLIP_COUNT];
extern u32 g_clipNameHashes[101];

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
