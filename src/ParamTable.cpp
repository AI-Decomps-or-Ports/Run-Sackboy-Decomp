/* The table of all shader inputs, filled at the start of the app. */
#include "ParamTable.h"

/** _PREkX::Register sets the inputs that come before kX, the last one first. In the original a macro did this too, as the names
 *  show. */
#define PARAMETER(Id, Type, shaderName, Previous)           \
    struct ParamTable::_PRE##Id {                          \
        static void Register(Parameter* parameters) {      \
            parameters[Previous].type = PARAMETER_##Type;  \
            parameters[Previous].name = shaderName;        \
            parameters[Previous].value = 0;                \
            _PRE##Previous::Register(parameters);          \
        }                                                  \
    };

struct ParamTable::_PREkTime {
    static void Register(Parameter* parameters) {}
};
PARAMETER(kWorld, FLOAT, "time", kTime)
PARAMETER(kViewProj, MATRIX, "world", kWorld)
PARAMETER(kWorldViewProj, MATRIX, "viewproj", kViewProj)
PARAMETER(kShadowViewProj, MATRIX, "worldviewproj", kWorldViewProj)
PARAMETER(kEyePos, MATRIX, "shadowviewproj", kShadowViewProj)
PARAMETER(kEyeDir, VEC3, "eyepos", kEyePos)
PARAMETER(kLightDir, VEC3, "eyedir", kEyeDir)
PARAMETER(kLightCol, VEC3, "lightdir", kLightDir)
PARAMETER(kExtrudeDir, VEC3, "lightcol", kLightCol)
PARAMETER(kAmbientCol, VEC3, "extrudedir", kExtrudeDir)
PARAMETER(kReflectAlpha, VEC3, "ambientcol", kAmbientCol)
PARAMETER(kDiffuse, FLOAT, "reflectalpha", kReflectAlpha)
PARAMETER(kTint, VEC4, "diffuse", kDiffuse)
PARAMETER(kTex, VEC4, "tint", kTint)
PARAMETER(kTex1, TEXTURE, "tex", kTex)
PARAMETER(kTex2, TEXTURE, "tex1", kTex1)
PARAMETER(kTex3, TEXTURE, "tex2", kTex2)
PARAMETER(kShadowMap, TEXTURE, "tex3", kTex3)
PARAMETER(kBloom, TEXTURE, "shadowmap", kShadowMap)
PARAMETER(kSpecVec, TEXTURE, "bloom", kBloom)
PARAMETER(kSpecLut, TEXTURE, "specvec", kSpecVec)
PARAMETER(kNormCube, TEXTURE, "speclut", kSpecLut)
PARAMETER(kRefMap, TEXTURE, "normcube", kNormCube)
PARAMETER(kCubeMap, TEXTURE, "refmap", kRefMap)
PARAMETER(kOffset, TEXTURE, "cubemap", kCubeMap)
PARAMETER(kScale, VEC2, "offset", kOffset)
PARAMETER(kScaleUV, VEC2, "scale", kScale)
PARAMETER(kTranslate, VEC2, "scaleuv", kScaleUV)
PARAMETER(kTranslateUV, VEC2, "translate", kTranslate)
PARAMETER(kGlintX, VEC2, "translateuv", kTranslateUV)
PARAMETER(kOutlineColour, FLOAT, "glintx", kGlintX)
PARAMETER(kRecipScreen, COLOUR, "outlinecolour", kOutlineColour)
PARAMETER(kDisplacement, VEC4, "recipScreen", kRecipScreen)
PARAMETER(kBlend, FLOAT, "displacement", kDisplacement)
PARAMETER(kBlend2, FLOAT, "blend", kBlend)
PARAMETER(kBlend3, FLOAT, "blend2", kBlend2)
PARAMETER(kOrientUp, FLOAT, "blend3", kBlend3)
PARAMETER(kOrientRight, VEC3, "orientup", kOrientUp)
PARAMETER(kScaleBias2D, VEC3, "orientright", kOrientRight)
PARAMETER(kScale3D, VEC4, "scalebias2D", kScaleBias2D)
PARAMETER(kBias3D, VEC3, "scale3d", kScale3D)
PARAMETER(kScale3D1, VEC3, "bias3d", kBias3D)
PARAMETER(kBias3D1, VEC3, "scale3d1", kScale3D1)
PARAMETER(kScale3D2, VEC3, "bias3d1", kBias3D1)
PARAMETER(kBias3D2, VEC3, "scale3d2", kScale3D2)
PARAMETER(kScale3D3, VEC3, "bias3d2", kBias3D2)
PARAMETER(kBias3D3, VEC3, "scale3d3", kScale3D3)
PARAMETER(kBezierX, VEC3, "bias3d3", kBias3D3)
PARAMETER(kBezierY, VEC4, "bezierX", kBezierX)
PARAMETER(kBezierZ, VEC4, "bezierY", kBezierY)
PARAMETER(kHodographX, VEC4, "bezierZ", kBezierZ)
PARAMETER(kHodographY, VEC3, "hodoX", kHodographX)
PARAMETER(kHodographZ, VEC3, "hodoY", kHodographY)
PARAMETER(COUNT, VEC3, "hodoZ", kHodographZ)

ParamTable::ParamTable() { _PRECOUNT::Register(parameters); }
