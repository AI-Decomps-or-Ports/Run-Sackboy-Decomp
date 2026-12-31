#pragma once
#include "types.h"

class GenericModel;

/** One animation inside an AnimData: a range of its frames. */
struct AnimClip {
    int firstFrame;      /* 0x0 */
    int frameCount;      /* 0x4 */
    float unknown8;      /* 0x8, starts at 0.01 */
    int unknownC;        /* 0xc */

    AnimClip() : firstFrame(0), frameCount(0), unknown8(0.01f), unknownC(0) {}
};

/** Where a bone is in one frame. */
struct BoneFrame {
    UNKNOWN(0x0, 0x14);  /* probably the rotation and the scale */
    FVec3 position;      /* 0x14 */
};

struct AnimBone {
    u32 hash;            /* 0x0: StringCrc32 of its name */
    BoneFrame* frames;   /* 0x4 */
};

/** The animations of a model, with the path of every bone. */
struct AnimData {
    int frameCount;      /* 0x0, probably */
    int boneCount;       /* 0x4 */
    AnimClip clips[101]; /* 0x8 */
    AnimBone* bones;     /* 0x658 */

    AnimData() : frameCount(0), boneCount(0), bones(0) {}

    ~AnimData() { delete[] bones; }

    int FindBone(u32 hash) const {
        for (int i = 0; i < boneCount; i++)
            if (bones[i].hash == hash)
                return i;
        return -1;
    }
};

/** Animations by number. The names are the ones the code makes clear; the rest have none yet. */
enum AnimClipID {
    ANIM_CLIP_RUN = 6,             /* probably: what Sackboy starts with in a run */
    ANIM_CLIP_NEGATIVITRON_ROAR = 71,
    ANIM_CLIP_NEGATIVITRON_IDLE = 73,
    ANIM_CLIP_NONE = 102,
    ANIM_CLIP_COUNT = 102
};

/** Seconds it takes to blend into an animation. */
inline float GetAnimClipBlendDuration(AnimClipID clip) {
    static float sClipDuration[ANIM_CLIP_COUNT] = {
        0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.0f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f,
        0.1f, 0.1f, 0.1f, 0.02f, 0.02f, 0.02f, 0.02f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f,
        0.1f, 0.0f, 0.0f, 0.0f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f,
        0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f,
        0.1f, 0.1f, 0.0f, 0.01f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.0f, 0.0f, 0.1f, 0.0f, 0.0f, 0.1f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.1f};
    return sClipDuration[clip];
}

/** Plays an animation, and blends into it from the one before. */
class AnimBlend {
public:
    int fromClip;        /* 0x0 */
    int fromTicks;       /* 0x4 */
    int clip;            /* 0x8 */
    int ticks;           /* 0xc */
    int subFrameShift;   /* 0x10: ticks >> this is the frame */
    int subFrameMask;    /* 0x14: ticks & this is the part of a frame */
    int unknown18;       /* 0x18 */
    float subFrameScale; /* 0x1c: 1 / ticks per frame */
    bool finished;       /* 0x20, probably */
    bool reversed;       /* 0x21: plays backwards */
    float blend;         /* 0x24: from 0, the clip before, to 1 */
    float blendRate;     /* 0x28: blend per second */

    AnimBlend()
        : fromClip(ANIM_CLIP_NONE), fromTicks(0), clip(ANIM_CLIP_NONE), ticks(0), subFrameShift(2), subFrameMask(3),
          subFrameScale(0.25f), finished(false), reversed(false), blend(0.0f), blendRate(1.0f) {}

    void Render(GenericModel* model, const AnimData& data, u32 instance, u32 flags);
    FVec3 GetCurrentTrans(const AnimData& data, int bone);
    Matrix44 GetCurrentMatrix(const AnimData& data, int bone);

    /** Starts an animation, unless it is playing already and force is off. */
    void SetClip(int newClip, bool keepIfSame) {
        if (clip == newClip && keepIfSame)
            return;
        fromClip = clip;
        fromTicks = ticks;
        clip = newClip;
        ticks = 0;
        blend = 0.0f;
        blendRate = 1.0f / GetAnimClipBlendDuration((AnimClipID)newClip);
        finished = false;
    }
};
