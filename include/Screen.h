#pragma once
#include "types.h"

class PrimitiveBuffer;

/** What the game is showing: the main menu, the run or the sticker book. AppMain switches between them. */
class Screen {
public:
    virtual ~Screen() {}
    virtual void BeginLoad() = 0;
    virtual bool LoadStep(int step) = 0;
    virtual void Enter() = 0;
    virtual void Exit() = 0;
    virtual void RenderFrame2D(PrimitiveBuffer* buffer) = 0;
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer) = 0;
    virtual void RenderFrame3D() = 0;
    virtual void RenderFrameShadowBuffer() = 0;
    virtual void RenderFramePostCopy3D() = 0;
    virtual void UpdateFrame(float deltaTime) = 0;
};
