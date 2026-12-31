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

/** Direction, size and position of a bone now. */
Matrix44 AnimBlend::GetCurrentMatrix(const AnimData& data, int bone) {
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
    FVec3 fAX = fromA.GetAxis(0), fBX = fromB.GetAxis(0), tAX = toA.GetAxis(0), tBX = toB.GetAxis(0);
    FVec3 fAY = fromA.GetAxis(1), fBY = fromB.GetAxis(1), tAY = toA.GetAxis(1), tBY = toB.GetAxis(1);
    FVec3 fAZ = fromA.GetAxis(2), fBZ = fromB.GetAxis(2), tAZ = toA.GetAxis(2), tBZ = toB.GetAxis(2);
    FVec3 fromStart = fromA.position, fromEnd = fromB.position, toStart = toA.position, toEnd = toB.position;
    float fromPart = (float)(from.ticks & subFrameMask) * subFrameScale;
    float toPart = (float)(to.ticks & subFrameMask) * subFrameScale;
    FVec3 axisX = Lerp(Lerp(fAX, fBX, fromPart), Lerp(tAX, tBX, toPart), blend);
    FVec3 axisY = Lerp(Lerp(fAY, fBY, fromPart), Lerp(tAY, tBY, toPart), blend);
    FVec3 axisZ = Lerp(Lerp(fAZ, fBZ, fromPart), Lerp(tAZ, tBZ, toPart), blend);
    FVec3 position = Lerp(Lerp(fromStart, fromEnd, fromPart), Lerp(toStart, toEnd, toPart), blend);
    Matrix44 r;
    r.Row(0) = (float32x4_t){axisX.x, axisX.y, axisX.z, 0.0f};
    r.Row(1) = (float32x4_t){axisY.x, axisY.y, axisY.z, 0.0f};
    r.Row(2) = (float32x4_t){axisZ.x, axisZ.y, axisZ.z, 0.0f};
    r.Row(3) = (float32x4_t){position.x, position.y, position.z, 1.0f};
    return r;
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
        toFrame = toClip.frameCount - 1 - toFrame;
        fromNext = fromClip.frameCount - 1 - fromNext;
        toNext = toClip.frameCount - 1 - toNext;
    }
    fromFrame += fromClip.firstFrame;
    fromNext += fromClip.firstFrame;
    toFrame += toClip.firstFrame;
    toNext += toClip.firstFrame;
    if (blend < 1.0f)
        model->RenderModelBlend2Way(PROGRAM_OF_MESH, flags, 0, fromFrame, fromNext,
                                    (float)(from.ticks & subFrameMask) * subFrameScale, toFrame, toNext,
                                    (float)(to.ticks & subFrameMask) * subFrameScale, blend, meshMask);
    else
        model->RenderModelBlend(PROGRAM_OF_MESH, flags, 0, toFrame, toNext,
                                (float)(to.ticks & subFrameMask) * subFrameScale, meshMask);
}
