#include "AppMain.h"

class PrimitiveBuffer {
public:
    void SetTexture(const Texture* texture);
    void AddQuadClipFast(FVec2 a, FVec2 b, FVec2 c, FVec2 d, u32 colourA, u32 colourB, u32 colourC, u32 colourD);
};

namespace AppMain {

static float s_saveIconTime;   /**< seconds left */
static int s_loadingFrame;

/** ORIGINAL BEHAVIOR: the time is counted, but RenderSaveIcon does nothing, so the icon is never seen. */
void EnableSaveIcon() { s_saveIconTime = 2.0f; }

void UpdateSaveIcon() {
    if (s_saveIconTime > 0.0f)
        s_saveIconTime -= 1.0f / 60.0f;
}

/** The turning picture on the loading screen: 32 images in a texture, two frames each. */
void RenderLoadingTexture(FVec2 position, float size) {
    if (g_pLoadingTex) {
        int frame = s_loadingFrame;
        g_pPrimBuffer->SetTexture(g_pLoadingTex);
        float u = ((frame >> 1) & 3) * 0.25f;
        float v = ((frame >> 4) & 7) * 0.125f;
        g_pPrimBuffer->AddQuadClipFast(FVec2(position.x - size, position.y - size), FVec2(position.x + size, position.y + size),
                                       FVec2(u, v), FVec2(u + 0.25f, v + 0.125f), 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
        s_loadingFrame++;
    }
}

}  // namespace AppMain
