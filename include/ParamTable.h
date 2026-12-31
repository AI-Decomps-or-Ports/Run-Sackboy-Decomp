#pragma once
#include "types.h"

enum ParameterType {
    PARAMETER_FLOAT,
    PARAMETER_VEC2,
    PARAMETER_VEC3,
    PARAMETER_VEC4,
    PARAMETER_COLOUR,    /* UBNVec4 */
    PARAMETER_MATRIX,
    PARAMETER_TEXTURE
};

/** One input of the shaders: where its current value is. */
struct Parameter {
    int type;            /* 0x0, a ParameterType */
    const char* name;    /* 0x4, as in the shader's source */
    const void* value;   /* 0x8 */
};

/** All inputs that any shader of the game can have. */
class ParamTable {
public:
    /* Only the name kHodographY is known from the original; the others follow the names in the shaders. */
    enum Id {
        kTime, kWorld, kViewProj, kWorldViewProj, kShadowViewProj, kEyePos, kEyeDir, kLightDir, kLightCol, kExtrudeDir,
        kAmbientCol, kReflectAlpha, kDiffuse, kTint, kTex, kTex1, kTex2, kTex3, kShadowMap, kBloom, kSpecVec, kSpecLut,
        kNormCube, kRefMap, kCubeMap, kOffset, kScale, kScaleUV, kTranslate, kTranslateUV, kGlintX, kOutlineColour,
        kRecipScreen, kDisplacement, kBlend, kBlend2, kBlend3, kOrientUp, kOrientRight, kScaleBias2D, kScale3D, kBias3D,
        kScale3D1, kBias3D1, kScale3D2, kBias3D2, kScale3D3, kBias3D3, kBezierX, kBezierY, kBezierZ, kHodographX,
        kHodographY, kHodographZ, COUNT
    };

    Parameter parameters[COUNT];

    template <class T> void Set(Id id, const T* value) { parameters[id].value = value; }
};
