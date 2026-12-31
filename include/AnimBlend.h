#pragma once
#include "types.h"
#include <string.h>

class GenericModel;

/** One animation inside an AnimData: a range of its frames. */
struct AnimClip {
    int firstFrame;      /* 0x0 */
    int frameCount;      /* 0x4 */
    float unknown8;      /* 0x8, starts at 0.01 */
    bool loops;          /* 0xc, probably */
    bool unknownD;       /* 0xd */
    bool unknownE;       /* 0xe */
    bool unknownF;       /* 0xf */

    AnimClip()
        : firstFrame(0), frameCount(0), unknown8(0.01f), loops(false), unknownD(false), unknownE(false), unknownF(false) {}
};

/** Where a bone is in one frame. */
struct BoneFrame {
    short axes[9];       /* 0x0: the three axes, 4096 is 1.0. ORIGINAL BEHAVIOR: starts at 127 */
    short unknown12;     /* 0x12 */
    FVec3 position;      /* 0x14 */

    BoneFrame() {
        for (int i = 0; i < 9; i++)
            axes[i] = 127;
        unknown12 = 0;
        position.x = position.y = position.z = 0.0f;
    }

    FVec3 GetAxis(int i) const {
        return FVec3((float)axes[i * 3] * (1.0f / 4096.0f), (float)axes[i * 3 + 1] * (1.0f / 4096.0f),
                     (float)axes[i * 3 + 2] * (1.0f / 4096.0f));
    }
};

struct AnimBone {
    u32 hash;            /* 0x0: StringCrc32 of its name */
    BoneFrame* frames;   /* 0x4 */

    ~AnimBone() { delete[] frames; }
};

/** The animations that a model has. */
struct AnimClips {
    int frameCount;      /* 0x0, probably */
    int boneCount;       /* 0x4 */
    AnimClip clips[101]; /* 0x8 */

    AnimClips() : frameCount(0), boneCount(0) {}
};

/** The animations of a model, with the path of every bone. */
struct AnimData : AnimClips {
    AnimBone* bones;     /* 0x658 */

    AnimData() : bones(0) {}
    ~AnimData() { delete[] bones; }

    AnimData& operator=(const AnimData& other) {
        AnimClips::operator=(other);
        bones = other.bones;
        return *this;
    }

    int FindBone(u32 hash) const {
        for (int i = 0; i < boneCount; i++)
            if (bones[i].hash == hash)
                return i;
        return -1;
    }

    void Release() {
        if (bones) {
            delete[] bones;
            bones = 0;
        }
    }
};

/** Animations by number. The names are the ones the code makes clear; the rest have none yet. */
enum AnimClipID {
    ANIM_CLIP_RUN = 6,             /* probably: what Sackboy starts with in a run */
    ANIM_CLIP_FRONT_END = 38,      /* what Sackboy does in the main menu */
    ANIM_CLIP_NEGATIVITRON_ROAR = 71,
    ANIM_CLIP_NEGATIVITRON_IDLE = 73,
    ANIM_CLIP_CHEST_0 = 78,        /* the first chest: waiting, opening, open */
    ANIM_CLIP_CHEST_0_OPEN = 79,
    ANIM_CLIP_CHEST_0_OPENED = 80,
    ANIM_CLIP_CHEST_1 = 81,        /* the same for the second */
    ANIM_CLIP_CHEST_1_OPEN = 82,
    ANIM_CLIP_CHEST_1_OPENED = 83,
    ANIM_CLIP_SPRAY = 86,
    ANIM_CLIP_CONFETTI_0 = 87,
    ANIM_CLIP_CONFETTI_1 = 88,
    ANIM_CLIP_FIREWORKS = 89,
    ANIM_CLIP_90 = 90,
    ANIM_CLIP_GODRAYS = 91,
    ANIM_CLIP_PRIZE_0 = 92,        /* and one more for each prize */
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

/** An animation, and how far it is. */
struct AnimState {
    int clip;            /* 0x0, AnimClipID */
    u32 ticks;           /* 0x4 */

    AnimState() : clip(ANIM_CLIP_NONE), ticks(0) {}
};

/** Plays an animation, and blends into it from the one before. */
class AnimBlend {
public:
    AnimState from;      /* 0x0 */
    AnimState to;        /* 0x8 */
    int subFrameShift;   /* 0x10: ticks >> this is the frame */
    u32 subFrameMask;    /* 0x14: ticks & this is the part of a frame */
    int unknown18;       /* 0x18 */
    float subFrameScale; /* 0x1c: 1 / ticks per frame */
    bool finished;       /* 0x20, probably */
    bool reversed;       /* 0x21: plays backwards */
    float blend;         /* 0x24: from 0, the clip before, to 1 */
    float blendRate;     /* 0x28: blend per second */

    AnimBlend()
        : subFrameShift(2), subFrameMask(3), subFrameScale(0.25f), finished(false), reversed(false), blend(0.0f),
          blendRate(1.0f) {}

    void Render(GenericModel* model, const AnimData& data, u32 flags, u32 meshMask);
    FVec3 GetCurrentTrans(const AnimData& data, int bone);
    Matrix44 GetCurrentMatrix(const AnimData& data, int bone);

    /** Sets how many ticks a frame takes, as a power of two. */
    void SetSubFrames(int shift) {
        subFrameShift = shift;
        subFrameMask = (1 << shift) - 1;
        subFrameScale = 1.0f / (float)(1 << shift);
    }

    /** One frame further. At its end an animation starts again if it loops, or else stays there. */
    void Advance(const AnimData& data, float deltaTime) {
        if (from.clip != ANIM_CLIP_NONE) {
            const AnimClip& clip = data.clips[from.clip];
            int frameCount = clip.frameCount;
            int shift = subFrameShift;
            if (clip.loops)
                from.ticks = (from.ticks + 1) % (frameCount << shift);
            else if (from.ticks < (u32)((frameCount - 1) << shift))
                from.ticks++;
        }
        if (to.clip != ANIM_CLIP_NONE) {
            const AnimClip& clip = data.clips[to.clip];
            int frameCount = clip.frameCount;
            int shift = subFrameShift;
            if (clip.loops)
                to.ticks = (to.ticks + 1) % (frameCount << shift);
            else if (to.ticks < (u32)((frameCount - 1) << shift))
                to.ticks++;
            else
                finished = true;
        }
        blend += blendRate * deltaTime;
        if (blend > 1.0f)
            blend = 1.0f;
    }

    /** Blends into an animation from its start. If it is playing already, that needs restart. */
    void SetClip(int clip, bool restart) {
        if (to.clip != clip || restart == true) {
            from = to;
            to.clip = clip;
            to.ticks = 0;
            blend = 0.0f;
            blendRate = 1.0f / GetAnimClipBlendDuration((AnimClipID)clip);
            finished = false;
        }
    }
};
