#include "AnimBlend.h"

#include "Engine.h"

/** Position of a bone now. */
FVec3 AnimBlend::GetCurrentTrans(const AnimData& data, int bone) {
    const AnimClip& fromClip = data.clips[from.clip];
    const AnimClip& toClip = data.clips[to.clip];
    int fromFrame = from.ticks >> subFrameShift;
    int fromNext = (fromFrame + 1) % fromClip.frameCount;
    int toFrame = to.ticks >> subFrameShift;
    int toNext = (toFrame + 1) % toClip.frameCount;
    const BoneFrame* frames = data.bones[bone].frames;
    const BoneFrame& fromA = frames[fromClip.firstFrame + fromFrame];
    const BoneFrame& fromB = frames[fromClip.firstFrame + fromNext];
    const BoneFrame& toA = frames[toClip.firstFrame + toFrame];
    const BoneFrame& toB = frames[toClip.firstFrame + toNext];
    FVec3 fromStart = fromA.position;
    FVec3 fromEnd = fromB.position;
    FVec3 toStart = toA.position;
    FVec3 toEnd = toB.position;
    float fromPart = (float)(from.ticks & subFrameMask) * subFrameScale;
    float toPart = (float)(to.ticks & subFrameMask) * subFrameScale;
    return Lerp(Lerp(fromStart, fromEnd, fromPart), Lerp(toStart, toEnd, toPart), blend);
}

void AnimBlend::Render(GenericModel* model, const AnimData& data, u32 flags, u32 meshMask) {
    if (!model)
        return;
    const AnimClip& fromClip = data.clips[from.clip];
    const AnimClip& toClip = data.clips[to.clip];
    int fromFrame = from.ticks >> subFrameShift;
    int fromNext = (fromFrame + 1) % fromClip.frameCount;
    int toFrame = to.ticks >> subFrameShift;
    int toNext = (toFrame + 1) % toClip.frameCount;
    if (reversed) {
        fromFrame = fromClip.frameCount - 1 - fromFrame;
        fromNext = fromClip.frameCount - 1 - fromNext;
        toFrame = toClip.frameCount - 1 - toFrame;
        toNext = toClip.frameCount - 1 - toNext;
    }
    fromFrame += fromClip.firstFrame;
    fromNext += fromClip.firstFrame;
    toFrame += toClip.firstFrame;
    toNext += toClip.firstFrame;
    if (blend < 1.0f)
        model->RenderModelBlend2Way(Shaders::PROGRAM_MODEL_BLEND, flags, 0, fromFrame, fromNext,
                                    (float)(from.ticks & subFrameMask) * subFrameScale, toFrame, toNext,
                                    (float)(to.ticks & subFrameMask) * subFrameScale, blend, meshMask);
    else
        model->RenderModelBlend(Shaders::PROGRAM_MODEL_BLEND, flags, 0, toFrame, toNext,
                                (float)(to.ticks & subFrameMask) * subFrameScale, meshMask);
}
