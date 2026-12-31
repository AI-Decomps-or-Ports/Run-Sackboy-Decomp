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
    ParameterType type;  /* 0x0 */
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

    /* Each fills the table up to one input, see ParamTable.cpp. */
    struct _PREkTime;
    struct _PREkWorld;
    struct _PREkViewProj;
    struct _PREkWorldViewProj;
    struct _PREkShadowViewProj;
    struct _PREkEyePos;
    struct _PREkEyeDir;
    struct _PREkLightDir;
    struct _PREkLightCol;
    struct _PREkExtrudeDir;
    struct _PREkAmbientCol;
    struct _PREkReflectAlpha;
    struct _PREkDiffuse;
    struct _PREkTint;
    struct _PREkTex;
    struct _PREkTex1;
    struct _PREkTex2;
    struct _PREkTex3;
    struct _PREkShadowMap;
    struct _PREkBloom;
    struct _PREkSpecVec;
    struct _PREkSpecLut;
    struct _PREkNormCube;
    struct _PREkRefMap;
    struct _PREkCubeMap;
    struct _PREkOffset;
    struct _PREkScale;
    struct _PREkScaleUV;
    struct _PREkTranslate;
    struct _PREkTranslateUV;
    struct _PREkGlintX;
    struct _PREkOutlineColour;
    struct _PREkRecipScreen;
    struct _PREkDisplacement;
    struct _PREkBlend;
    struct _PREkBlend2;
    struct _PREkBlend3;
    struct _PREkOrientUp;
    struct _PREkOrientRight;
    struct _PREkScaleBias2D;
    struct _PREkScale3D;
    struct _PREkBias3D;
    struct _PREkScale3D1;
    struct _PREkBias3D1;
    struct _PREkScale3D2;
    struct _PREkBias3D2;
    struct _PREkScale3D3;
    struct _PREkBias3D3;
    struct _PREkBezierX;
    struct _PREkBezierY;
    struct _PREkBezierZ;
    struct _PREkHodographX;
    struct _PREkHodographY;
    struct _PREkHodographZ;
    struct _PRECOUNT;

    Parameter parameters[COUNT];

    ParamTable();

    template <class T> void Set(Id id, const T* value) { parameters[id].value = value; }
};
