#include "AnimBlend.h"

#include "Engine.h"

/** Position of a bone now. */
FVec3 AnimBlend::GetCurrentTrans(const AnimData& data, int bone) {
    const AnimClip& from = data.clips[fromClip];
    const AnimClip& to = data.clips[clip];
    int fromFrame = fromTicks >> subFrameShift;
    int fromNext = (fromFrame + 1) % from.frameCount;
    int toFrame = ticks >> subFrameShift;
    int toNext = (toFrame + 1) % to.frameCount;
    const BoneFrame* frames = data.bones[bone].frames;
    const BoneFrame& fromA = frames[from.firstFrame + fromFrame];
    const BoneFrame& fromB = frames[from.firstFrame + fromNext];
    const BoneFrame& toA = frames[to.firstFrame + toFrame];
    const BoneFrame& toB = frames[to.firstFrame + toNext];
    float fromPart = (float)(fromTicks & subFrameMask) * subFrameScale;
    float toPart = (float)(ticks & subFrameMask) * subFrameScale;
    return Lerp(Lerp(fromA.position, fromB.position, fromPart), Lerp(toA.position, toB.position, toPart), blend);
}

void AnimBlend::Render(GenericModel* model, const AnimData& data, u32 flags, u32 meshMask) {
    if (!model)
        return;
    const AnimClip& from = data.clips[fromClip];
    const AnimClip& to = data.clips[clip];
    int fromFrame = fromTicks >> subFrameShift;
    int fromNext = (fromFrame + 1) % from.frameCount;
    int toFrame = ticks >> subFrameShift;
    int toNext = (toFrame + 1) % to.frameCount;
    if (reversed) {
        toNext = to.frameCount - 1 - toNext;
        toFrame = to.frameCount - 1 - toFrame;
        fromNext = from.frameCount - 1 - fromNext;
        fromFrame = from.frameCount - 1 - fromFrame;
    }
    fromFrame += from.firstFrame;
    fromNext += from.firstFrame;
    toFrame += to.firstFrame;
    toNext += to.firstFrame;
    float fromPart = (float)(fromTicks & subFrameMask) * subFrameScale;
    float toPart = (float)(ticks & subFrameMask) * subFrameScale;
    if (blend >= 1.0f)
        model->RenderModelBlend(Shaders::PROGRAM_MODEL_BLEND, flags, 0, toFrame, toNext, toPart, meshMask);
    else
        model->RenderModelBlend2Way(Shaders::PROGRAM_MODEL_BLEND, flags, 0, fromFrame, fromNext, fromPart, toFrame, toNext,
                                    toPart, blend, meshMask);
}
