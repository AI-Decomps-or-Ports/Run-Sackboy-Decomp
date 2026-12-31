#pragma once
#include "ParamTable.h"
#include "types.h"

/** A vertex and a fragment shader, linked. */
class Program {
public:
    u32 id;                  /* 0x0 */
    int uniformCount;        /* 0x4 */
    int textureUnitCount;    /* 0x8 */
    int samplerLocations[8]; /* 0xc: the uniform location for each texture unit */

    Program() : id(0) {}

    ~Program();
    bool Init(const char* vertexSource, const char* fragmentSource, bool es3);
    int GetUniformIndex(const char* name);
    int GetAttributeIndex(const char* name);
    int GetSamplerTexUnit(const char* name);
    void Enable();
    void SetConstant(u32 location, int componentCount, const float* values);
    void SetConstant(u32 location, float value);
    void SetConstant(u32 location, const FVec1& value);
    void SetConstant(u32 location, const FVec2& value);
    void SetConstant(u32 location, const FVec3& value);
    void SetConstant(u32 location, const FVec4& value);
    void SetConstant(u32 location, const Matrix44& value);
    void SetConstant(u32 location, u32 colour);
    void SetConstant(u32 location, const UBNVec4& value);
};

namespace Shaders {
/* Named after the shader files. */
enum ProgramName {
    GENERIC_VERTEX_CONSTANT,
    GENERIC_VERTEX_TEX,
    GENERIC_VERTEX_TEX_SKY_BOX,
    GENERIC_VERTEX_TEX_SIMPLE,
    GENERIC_VERTEX_TEX_SIMPLE_C,
    GENERIC_VERTEX_TEX_SIMPLE_ELECTRIC,
    GENERIC_VERTEX_TEX_SIMPLE_SPEC_BUMP,
    GENERIC_VERTEX_TEX_REFLECT,
    SHADOW_VERTEX_TEX_SIMPLE,
    SHADOW_VERTEX_TEX_SIMPLE_C,
    GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE,
    PROGRAM_11,                                          /* never loaded */
    GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_C,
    GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_CB,
    GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_C,
    GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_CB,
    GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_REFLECT_C,
    GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_REFLECT_CB,
    GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_REFLECT_C,
    GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_REFLECT_CB,
    PRIM_BUFFER_TEX_2D,
    PRIM_BUFFER_TEX_GLINT_2D,
    PRIM_BUFFER_COL_2D,
    PRIM_BUFFER_TEX_3D,
    PRIM_BUFFER_COL_3D,
    PARTICLE,
    PARTICLE_2D,
    POST_EFFECTS_BLOOM_COMPOSITE,
    POST_EFFECTS_BLOOM_GATE,
    POST_EFFECTS_BLOOM_BLUR,
    POST_EFFECTS_COPY,
    PREFAB_VERTEX_SIMPLE,
    PREFAB_SHADOW_SIMPLE,
    PREFAB_VERTEX_ELECTRIC,
    PREFAB_VERTEX_GOO,
    PARALLAX_VERTEX,
    BEZIER_TEX_3D,
    PROGRAM_COUNT
};

/** A shader program and the inputs that it uses. */
struct ProgramInfo {
    int* parameterIds;       /* 0x0: numbers in the ParamTable */
    int* locations;          /* 0x4: uniform location, or texture unit for a texture */
    int parameterCount;      /* 0x8 */
    ParamTable* paramTable;  /* 0xc */
    Program* program;        /* 0x10 */
};

bool CreatePrograms(ParamTable& paramTable);
bool ReleasePrograms();
ProgramInfo* GetProgram(ProgramName name);
void SetProgramConstants(ProgramInfo* info);
void SetProgramConstants(ProgramName name);
}

extern Shaders::ProgramInfo g_programInfo[Shaders::PROGRAM_COUNT];
extern Program* g_pCurrentProgram;
extern bool g_bProgramsInitialised;
