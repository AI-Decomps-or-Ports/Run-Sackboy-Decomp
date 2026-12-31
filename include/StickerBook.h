#pragma once
#include "MenuStickerBook.h"
#include "Screen.h"

/** The screen with the sticker book. All that is on it is in the menu page. */
class StickerBook : public Screen {
public:
    Menu::StickerBook menu;      /* 0x4 */

    virtual ~StickerBook() {}
    virtual void BeginLoad() {}
    virtual bool LoadStep(int step);
    virtual void Enter();
    virtual void Exit();
    virtual void RenderFrame2D(PrimitiveBuffer* buffer) {}
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void RenderFrame3D() {}
    virtual void RenderFrameShadowBuffer() {}
    virtual void RenderFramePostCopy3D() {}
    virtual void UpdateFrame(float deltaTime);
};
