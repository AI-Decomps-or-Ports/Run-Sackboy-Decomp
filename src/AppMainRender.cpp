/* AppMain: textures, lights and the size of the screen. */
#include "AppMain.h"
#include "ParamTable.h"
#include "Texture.h"

#include <GLES2/gl2.h>

namespace Hud { void AddAtlas(Texture* texture); void DeleteAtlas(Texture* texture); }
namespace Menu { void UpdateLayout(); }
namespace Resource {
int GetScreenWidth();
int GetScreenHeight();
int GetDevice();
int GetDepthTextureIndex();
Texture* LoadAtlas(const char* path);
Texture* LoadCubeMap(const char* path);
bool TouchGetActive(int touch);
FVec2 TouchGetPosition(int touch);
FVec2 TouchGetDragDelta(int touch);
bool TouchIsRear(int touch);
int GetMaxTouch();
}

namespace AppMain {

void AddWhiteOut(float amount) {
    float whiteOut = g_whiteOut + amount;
    if (whiteOut < 0.0f)
        whiteOut = 0.0f;
    if (whiteOut > 1.0f)
        whiteOut = 1.0f;
    g_whiteOut = whiteOut;
}

void LoadFeTex() {
    g_pFeTex = Resource::LoadAtlas("Textures/fe0");
    Hud::AddAtlas(g_pFeTex);
    g_pFeTex->SetWrapU(false);
    g_pFeTex->SetWrapV(false);
}

void ReleaseFeTex() {
    Hud::DeleteAtlas(g_pFeTex);
    if (g_pFeTex) {
        delete g_pFeTex;
        g_pFeTex = 0;
    }
    g_pFeTex = 0;
}

void LoadStickerTex() {
    g_pStickerTex = Resource::LoadAtlas("Textures/sticker0");
    Hud::AddAtlas(g_pStickerTex);
    g_pStickerTex->SetWrapU(false);
    g_pStickerTex->SetWrapV(false);
}

void ReleaseStickerTex() {
    Hud::DeleteAtlas(g_pStickerTex);
    if (g_pStickerTex) {
        delete g_pStickerTex;
        g_pStickerTex = 0;
    }
    g_pStickerTex = 0;
}

/** Chooses how large the menus are drawn from the height of the screen: they are made for about 768 lines. */
void InitResolutionScalar() {
    int height = Resource::GetScreenHeight();
    g_resolutionScalar = 1.0f;
    if (height <= 320)
        g_resolutionScalar = 2.0f;
    else if (height <= 500)
        g_resolutionScalar = 1.5f;
    else if (height <= 600)
        g_resolutionScalar = 1.25f;
    else if (height > 800 && height <= 1200)
        g_resolutionScalar = 0.75f;
    else if (height > 1200)
        g_resolutionScalar = 0.5f;
    g_resolutionScalarRecip = 1.0f / g_resolutionScalar;
}

float GetLogicalWidth() { return g_resolutionScalar * Resource::GetScreenWidth(); }
float GetLogicalHeight() { return g_resolutionScalar * Resource::GetScreenHeight(); }
FVec2 GetLogicalScreenSize() {
    int width = Resource::GetScreenWidth();
    int height = Resource::GetScreenHeight();
    return FVec2(width * g_resolutionScalar, height * g_resolutionScalar);
}

FVec2 LogicalToPhysical(const FVec2& position) { return position * g_resolutionScalarRecip; }
FVec2 PhysicalToLogical(const FVec2& position) { return position * g_resolutionScalar; }

void SetShadowSize(float halfWidth, float halfHeight) {
    g_shadowHalfX = halfWidth;
    g_shadowHalfY = halfHeight;
}

void SetCubeMap(const char* path) {
    delete g_pCubeMapTex;
    g_pCubeMapTex = Resource::LoadCubeMap(path);
    g_paramTable.Set(ParamTable::kCubeMap, g_pCubeMapTex);
}

/** Whether pickups and menu models may be drawn into a texture first. Newer devices only, probably. */
bool GetEnableOffscreenRender() {
    int device = Resource::GetDevice();
    if (device < 11)
        return false;
    switch (device) {
        case 13:
        case 14:
        case 18:
            return false;
    }
    return true;
}

void SetCullFace() {
    if (g_bReversed)
        glCullFace(GL_FRONT);
    else
        glCullFace(GL_BACK);
}

void SetDefaultLights() {
    if (g_pGame) {
        float ambient = g_pGame->config.ambient;
        g_ambientcol = FVec3(ambient, ambient, ambient);
        float diffuse = g_pGame->config.diffuse;
        g_lightcol = FVec3(diffuse, diffuse, diffuse);
    }
    g_paramTable.Set(ParamTable::kLightCol, &g_lightcol);
    g_paramTable.Set(ParamTable::kAmbientCol, &g_ambientcol);
    g_paramTable.Set(ParamTable::kReflectAlpha, &g_reflectAlpha);
}

void ResizeBuffers(int width, int height) {
    if (g_pCopyBuffer) {
        delete g_pCopyBuffer;
        g_pCopyBuffer = new Texture(width, height, true, 0, 0, Resource::GetDepthTextureIndex(), false);
    }
    Menu::UpdateLayout();
}

/** Position of the first finger on the screen. */
bool TouchGetPosition(FVec2* outPosition) {
    for (int i = 0; i < 5; i++) {
        if (Resource::TouchGetActive(i) == true) {
            FVec2 position = Resource::TouchGetPosition(i);
            if (outPosition)
                *outPosition = PhysicalToLogical(position);
            return true;
        }
    }
    return false;
}

/** The movement of the finger that moved most. */
FVec2 TouchGetDragDelta(bool allowRear) {
    FVec2 result(0.0f, 0.0f);
    float longest = 0.0f;
    for (int i = 0; i < Resource::GetMaxTouch(); i++) {
        if (Resource::TouchGetActive(i) == true && (Resource::TouchIsRear(i) != true || allowRear == true)) {
            FVec2 delta = PhysicalToLogical(Resource::TouchGetDragDelta(i));
            float length = delta.x * delta.x + delta.y * delta.y;
            if (length > longest) {
                longest = length;
                result = delta;
            }
        }
    }
    return result;
}

/** Whether a finger is inside a rectangle. */
bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowRear) {
    FVec2 low = position;
    FVec2 high = position + size;
    low.x *= g_resolutionScalarRecip;
    low.y *= g_resolutionScalarRecip;
    high.x *= g_resolutionScalarRecip;
    high.y *= g_resolutionScalarRecip;
    for (int i = 0; i < 5; i++) {
        if (Resource::TouchGetActive(i) == true && (Resource::TouchIsRear(i) != true || allowRear == true)) {
            FVec2 touch = Resource::TouchGetPosition(i);
            if (touch.x >= low.x && touch.y >= low.y && touch.x < high.x && touch.y < high.y) {
                if (outPosition)
                    *outPosition = PhysicalToLogical(touch);
                return true;
            }
        }
    }
    return false;
}

}  // namespace AppMain
