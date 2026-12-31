#include "Shaders.h"

#include <string.h>

#include "Texture.h"

namespace Resource {
bool SupportOpenGLES3();
Program* LoadProgram(const char* vertexPath, const char* fragmentPath, bool es3);
}

bool g_bProgramsInitialised;
Shaders::ProgramInfo g_programInfo[Shaders::PROGRAM_COUNT];

/** Loads a shader and finds out which inputs it has. */
bool InitProgram(Shaders::ProgramName name, const char* path, ParamTable& paramTable, bool es3) {
    Shaders::ProgramInfo& info = g_programInfo[name];
    info.program = Resource::LoadProgram(path, path, es3);
    info.paramTable = &paramTable;
    info.parameterCount = 0;
    for (u32 i = 0; i < ParamTable::COUNT; i++) {
        const Parameter& parameter = paramTable.parameters[i];
        int location;
        if (parameter.type == PARAMETER_TEXTURE)
            location = info.program->GetSamplerTexUnit(parameter.name);
        else
            location = info.program->GetUniformIndex(parameter.name);
        if (location != -1)
            info.parameterCount++;
    }
    info.parameterIds = new int[info.parameterCount];
    info.locations = new int[info.parameterCount];
    int used = 0;
    for (u32 i = 0; i < ParamTable::COUNT; i++) {
        if (used >= info.parameterCount)
            break;
        const Parameter& parameter = paramTable.parameters[i];
        info.parameterIds[used] = i;
        if (parameter.type == PARAMETER_TEXTURE)
            info.locations[used] = info.program->GetSamplerTexUnit(parameter.name);
        else
            info.locations[used] = info.program->GetUniformIndex(parameter.name);
        if (info.locations[used] != -1)
            used++;
    }
    return true;
}

bool Shaders::CreatePrograms(ParamTable& paramTable) {
    memset(g_programInfo, 0, sizeof(g_programInfo));
    InitProgram(GENERIC_VERTEX_CONSTANT, "Shaders/GenericVertexConstant", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX, "Shaders/GenericVertexTex", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SKY_BOX, "Shaders/GenericVertexTexSkyBox", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE, "Shaders/GenericVertexTexSimple", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_C, "Shaders/GenericVertexTexSimpleC", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_ELECTRIC, "Shaders/GenericVertexTexSimpleElectric", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_SPEC_BUMP, "Shaders/GenericVertexTexSimpleSpecBump", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_REFLECT, "Shaders/GenericVertexTexReflect", paramTable, false);
    if (Resource::SupportOpenGLES3() == true) {
        InitProgram(SHADOW_VERTEX_TEX_SIMPLE, "Shaders/ShadowVertexTexSimpleES3", paramTable, true);
        InitProgram(SHADOW_VERTEX_TEX_SIMPLE_C, "Shaders/ShadowVertexTexSimpleCES3", paramTable, true);
    } else {
        InitProgram(SHADOW_VERTEX_TEX_SIMPLE, "Shaders/ShadowVertexTexSimple", paramTable, false);
        InitProgram(SHADOW_VERTEX_TEX_SIMPLE_C, "Shaders/ShadowVertexTexSimpleC", paramTable, false);
    }
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE, "Shaders/GenericVertexTexSimpleBlendShape", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_C, "Shaders/GenericVertexTexSimpleBlendShapeC", paramTable,
                false);
    InitProgram(GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_C, "Shaders/GenericVertexTex2WayBlendShapeC", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_CB, "Shaders/GenericVertexTexSimpleBlendShapeCB", paramTable,
                false);
    InitProgram(GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_CB, "Shaders/GenericVertexTex2WayBlendShapeCB", paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_REFLECT_C, "Shaders/GenericVertexTexSimpleBlendShapeReflectC",
                paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_REFLECT_C, "Shaders/GenericVertexTex2WayBlendShapeReflectC",
                paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_REFLECT_CB, "Shaders/GenericVertexTexSimpleBlendShapeReflectCB",
                paramTable, false);
    InitProgram(GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_REFLECT_CB, "Shaders/GenericVertexTex2WayBlendShapeReflectCB",
                paramTable, false);
    InitProgram(PRIM_BUFFER_TEX_2D, "Shaders/PrimBufferTex2D", paramTable, false);
    InitProgram(PRIM_BUFFER_TEX_GLINT_2D, "Shaders/PrimBufferTexGlint2D", paramTable, false);
    InitProgram(PRIM_BUFFER_COL_2D, "Shaders/PrimBufferCol2D", paramTable, false);
    InitProgram(PRIM_BUFFER_TEX_3D, "Shaders/PrimBufferTex3D", paramTable, false);
    InitProgram(PRIM_BUFFER_COL_3D, "Shaders/PrimBufferCol3D", paramTable, false);
    InitProgram(PARTICLE, "Shaders/Particle", paramTable, false);
    InitProgram(PARTICLE_2D, "Shaders/Particle2D", paramTable, false);
    InitProgram(POST_EFFECTS_BLOOM_COMPOSITE, "Shaders/PostEffectsBloomComposite", paramTable, false);
    InitProgram(POST_EFFECTS_BLOOM_GATE, "Shaders/PostEffectsBloomGate", paramTable, false);
    InitProgram(POST_EFFECTS_BLOOM_BLUR, "Shaders/PostEffectsBloomBlur", paramTable, false);
    InitProgram(POST_EFFECTS_COPY, "Shaders/PostEffectsCopy", paramTable, false);
    InitProgram(PREFAB_VERTEX_SIMPLE, "Shaders/PrefabVertexSimple", paramTable, false);
    if (Resource::SupportOpenGLES3() == true)
        InitProgram(PREFAB_SHADOW_SIMPLE, "Shaders/PrefabShadowSimpleES3", paramTable, true);
    else
        InitProgram(PREFAB_SHADOW_SIMPLE, "Shaders/PrefabShadowSimple", paramTable, false);
    InitProgram(PREFAB_VERTEX_ELECTRIC, "Shaders/PrefabVertexElectric", paramTable, false);
    InitProgram(PREFAB_VERTEX_GOO, "Shaders/PrefabVertexGoo", paramTable, false);
    InitProgram(BEZIER_TEX_3D, "Shaders/BezierTex3D", paramTable, false);
    InitProgram(PARALLAX_VERTEX, "Shaders/ParallaxVertex", paramTable, false);
    g_bProgramsInitialised = true;
    return true;
}

bool Shaders::ReleasePrograms() {
    if (!g_bProgramsInitialised)
        return false;
    for (int i = 0; i < PROGRAM_COUNT; i++) {
        delete g_programInfo[i].program;
        delete[] g_programInfo[i].locations;
        delete[] g_programInfo[i].parameterIds;
    }
    memset(g_programInfo, 0, sizeof(g_programInfo));
    return true;
}

Shaders::ProgramInfo* Shaders::GetProgram(ProgramName name) { return &g_programInfo[name]; }

/** Sends the current values of all inputs to the graphics card. */
void Shaders::SetProgramConstants(ProgramInfo* info) {
    Program* program = info->program;
    for (int i = 0; i < info->parameterCount; i++) {
        const Parameter& parameter = info->paramTable->parameters[info->parameterIds[i]];
        switch (parameter.type) {
        case PARAMETER_FLOAT: program->SetConstant(info->locations[i], *(const float*)parameter.value); break;
        case PARAMETER_VEC2: program->SetConstant(info->locations[i], *(const FVec2*)parameter.value); break;
        case PARAMETER_VEC3: program->SetConstant(info->locations[i], *(const FVec3*)parameter.value); break;
        case PARAMETER_VEC4: program->SetConstant(info->locations[i], *(const FVec4*)parameter.value); break;
        case PARAMETER_COLOUR: program->SetConstant(info->locations[i], *(const UBNVec4*)parameter.value); break;
        case PARAMETER_MATRIX: program->SetConstant(info->locations[i], *(const Matrix44*)parameter.value); break;
        case PARAMETER_TEXTURE:
            if (parameter.value)
                ((const Texture*)parameter.value)->Enable(info->locations[i]);
            break;
        }
    }
}

void Shaders::SetProgramConstants(ProgramName name) { SetProgramConstants(&g_programInfo[name]); }
