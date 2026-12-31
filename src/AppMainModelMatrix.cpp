/* What the shaders need to know about each model, and about surfaces that bend the picture. In the original this is a part of
 * AppMain.cpp; it is a file of its own so that the static variables here do not move those that AppMain.cpp shares with the
 * menu pages (Menu::MenuColours). */
#include "AppMainInline.h"
#include "ParamTable.h"
#include "Texture.h"

namespace AppMain {
extern Vectormath::Aos::Matrix4 g_worldviewproj, g_world;
extern Texture* g_pRefractTex;
extern FVec3 g_lightdir, g_extrudedir;

/** For surfaces that bend the picture behind them: that picture, and how far it moves. */
void SetReflectParams() {
    ParamTable* parameters = Shaders::GetProgram(Shaders::PREFAB_VERTEX_SIMPLE)->paramTable;
    static FVec4 s_recipScreen;
    Texture* texture;
    float width, height, aspect, amount;
    if (GetEnableOffscreenRender()) {
        texture = g_pFrameBuffer;
        width = texture->width;
        height = texture->height;
        aspect = width / height;
        amount = 0.01f;
    } else {
        texture = g_pRefractTex;
        width = GetLogicalWidth();
        height = GetLogicalHeight();
        aspect = width / height;
        amount = 0.1f;
    }
    s_recipScreen = FVec4(1.0f / width, 1.0f / height, aspect * amount, amount);
    parameters->Set(ParamTable::kRecipScreen, &s_recipScreen);
    parameters->Set(ParamTable::kTex1, texture);
}

/** Sets where the next model is, for all shaders: its matrix, and the light and the eye as they are for the model. */
void SetModelMatrix(const Matrix44& matrix, float scale) {
    using namespace Vectormath::Aos;
    static Matrix4 s_world;
    static Matrix4 s_scaledWorld;
    static Matrix4 s_inverseWorld;
    static Matrix4 s_shadow;
    static Vector4 s_lightDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_extrudeDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_eyePos(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_eyeDir(0.0f, 0.0f, 0.0f, 0.0f);
    s_world = Matrix4(matrix);
    s_inverseWorld = OrthoInverse(s_world);
    if (scale != 1.0f)
        s_scaledWorld = Matrix4::Scale(scale) * s_world;
    else
        s_scaledWorld = s_world;
    if (g_bShadowPass) {
        g_worldviewproj = s_scaledWorld * g_lightViewProj;
    } else {
        g_worldviewproj = s_scaledWorld * g_viewproj;
        s_shadow = s_scaledWorld * g_shadowViewProj;
    }
    s_lightDir = TransformDirection(s_inverseWorld, g_lightdir);
    s_extrudeDir = s_lightDir * -10.0f;
    s_eyePos = TransformPoint(s_inverseWorld, g_eyePos) * (1.0f / scale);
    /* ORIGINAL BEHAVIOR: turns and moves the direction as if it were a point. */
    s_eyeDir = TransformPoint(s_inverseWorld, g_eyeDir);
    g_paramTable.Set(ParamTable::kWorld, &s_world);
    g_paramTable.Set(ParamTable::kWorldViewProj, &g_worldviewproj);
    g_paramTable.Set(ParamTable::kShadowViewProj, &s_shadow);
    g_paramTable.Set(ParamTable::kShadowMap, g_pShadowBuffer);
    g_paramTable.Set(ParamTable::kEyePos, &s_eyePos);
    g_paramTable.Set(ParamTable::kEyeDir, &s_eyeDir);
    g_paramTable.Set(ParamTable::kLightDir, &s_lightDir);
    g_paramTable.Set(ParamTable::kExtrudeDir, &s_extrudeDir);
}

/** The same with a camera of its own. ORIGINAL BEHAVIOR: here the shaders get the matrix with the scale, and no direction of
 *  the eye. */
void SetModelMatrix(const Matrix44& matrix, const Matrix44& view, const Matrix44& projection, float scale) {
    using namespace Vectormath::Aos;
    static Matrix4 s_world;
    static Matrix4 s_inverseWorld;
    static Matrix4 s_shadow;
    static Matrix4 s_viewProj;
    static Vector4 s_lightDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_extrudeDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_eyePos(0.0f, 0.0f, 0.0f, 0.0f);
    s_viewProj = Matrix4(view * projection);
    s_world = Matrix4(matrix);
    s_inverseWorld = OrthoInverse(s_world);
    if (scale != 1.0f)
        s_world = Matrix4::Scale(scale) * s_world;
    if (g_bShadowPass) {
        g_worldviewproj = s_world * g_lightViewProj;
    } else {
        g_worldviewproj = s_world * s_viewProj;
        s_shadow = s_world * g_shadowViewProj;
    }
    s_lightDir = TransformDirection(s_inverseWorld, g_lightdir);
    s_extrudeDir = s_lightDir * -10.0f;
    s_eyePos = TransformPoint(s_inverseWorld, g_eyePos) * (1.0f / scale);
    g_paramTable.Set(ParamTable::kWorld, &s_world);
    g_paramTable.Set(ParamTable::kViewProj, &s_viewProj);
    g_paramTable.Set(ParamTable::kWorldViewProj, &g_worldviewproj);
    g_paramTable.Set(ParamTable::kShadowViewProj, &s_shadow);
    g_paramTable.Set(ParamTable::kShadowMap, g_pShadowBuffer);
    g_paramTable.Set(ParamTable::kEyePos, &s_eyePos);
    g_paramTable.Set(ParamTable::kLightDir, &s_lightDir);
    g_paramTable.Set(ParamTable::kExtrudeDir, &s_extrudeDir);
}
}
