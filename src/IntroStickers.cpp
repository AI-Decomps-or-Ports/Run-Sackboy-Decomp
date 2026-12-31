#include "IntroStickers.h"

#include <GLES2/gl2.h>
#include <math.h>
#include <string.h>

#include "AppMain.h"
#include "BufferObject.h"
#include "GenericMesh.h"
#include "ParamTable.h"
#include "Shaders.h"
#include "Texture.h"

namespace Resource { Texture* LoadTexture(const char* path, bool unknown1, bool unknown2); }
namespace AppMain { void SetModelMatrix(const Matrix44& matrix, float scale); }
namespace VeryRandom {
u32 Get();
inline float GetRange(float low, float high) { return (float)(Get() & 0x7fff) * (1.0f / 32767.0f) * (high - low) + low; }
}

static IntroStickers::Vertex* s_pVertices;

IntroStickers::IntroStickers() {
    Program* program = Shaders::GetProgram(Shaders::GENERIC_VERTEX_TEX_SKY_BOX)->program;
    u32 attributes = program->GetAttributeIndex("position") & 15;
    attributes |= (program->GetAttributeIndex("color") & 15) << 4;
    attributes |= (program->GetAttributeIndex("texcoord") & 15) << 8;
    binding = attributes;
    texture = Resource::LoadTexture("Textures/introStickers", false, false);
    currentBuffer = 0;
    for (int i = 0; i < BUFFER_COUNT; i++) {
        buffers[i] = new VertexBuffer(VERTEX_COUNT * sizeof(Vertex), true, 0);
        buffers[i]->attributeCount = 3;
        buffers[i]->stride = sizeof(Vertex);
        buffers[i]->format = VERTEX_FLOAT3 | VERTEX_UBYTE4N << 4 | VERTEX_FLOAT2 << 8;
    }
    for (int i = 0; i < STICKER_COUNT; i++) {
        positions[i] = FVec3(VeryRandom::GetRange(-8.0f, 2.0f), VeryRandom::GetRange(0.0f, 6.0f), i * 0.25f + -2.1f);
        if (i < 8)
            positions[i].z += -1.0f;
        /* ORIGINAL BEHAVIOR: meant to turn degrees into radians, but does the opposite. */
        angles[i] = VeryRandom::GetRange(0.0f, 360.0f) * (180.0f / 3.14159f);
    }
    if (!s_pVertices)
        s_pVertices = new Vertex[VERTEX_COUNT];
    fade = 1.0f;
}

#define DELETE(pointer) \
    if (pointer) {      \
        delete pointer; \
        pointer = 0;    \
    }

IntroStickers::~IntroStickers() {
    for (int i = 0; i < BUFFER_COUNT; i++)
        DELETE(buffers[i])
    DELETE(texture)
}

/** Moves the stickers and fills the next vertex buffer. */
void IntroStickers::Update(float deltaTime, bool fadeOut) {
    if (fadeOut) {
        fade -= deltaTime;
        if (fade <= 0.0f)
            return;
    }
    int vertex = 0;
    for (int i = 0; i < STICKER_COUNT; i++) {
        positions[i].y += 0.01f;
        if (positions[i].y > 6.0f) {
            positions[i].x = VeryRandom::GetRange(-8.0f, 2.0f);
            positions[i].y = 0.0f;
        }
        int picture = STICKER_COUNT - 1 - i;
        float u0 = (picture & 3) * 0.25f;
        float v0 = (picture / 4) * 0.25f;
        float u1 = u0 + 0.25f;
        float v1 = v0 + 0.25f;
        /* Fades in over the first unit of the way up and out over the last. */
        float alpha = positions[i].y;
        if (alpha > 1.0f) {
            float over = alpha - 5.0f;
            if (over < 0.0f)
                over = 0.0f;
            alpha = 1.0f - over;
            if (alpha < 0.0f)
                alpha = 0.0f;
        }
        angles[i] += (i % 5) * 0.001f + 0.001f;
        if (angles[i] > 6.28318f)
            angles[i] = 0.0f;
        float angle = angles[i];
        if (i & 1)
            angle = -angle;
        float s = sinf(angle);
        float c = cosf(angle);
        u32 colour = (u32)(int)(alpha * fade * 255.0f) << 24 | 0xffffff;

        /* The corners of the turned square, from the middle. */
        const float half = 0.3f;
        FVec3 corner0(s * -half + c * -half, s * half + c * -half, 0.0f);
        FVec3 corner1(s * -half + c * half, s * -half + c * -half, 0.0f);
        FVec3 corner2(s * half + c * half, s * -half + c * half, 0.0f);
        FVec3 corner3(s * half + c * -half, s * half + c * half, 0.0f);
        s_pVertices[vertex++].Set(corner0 + positions[i], colour, u0, v0);
        s_pVertices[vertex++].Set(corner1 + positions[i], colour, u1, v0);
        s_pVertices[vertex++].Set(corner2 + positions[i], colour, u1, v1);
        s_pVertices[vertex++].Set(corner0 + positions[i], colour, u0, v0);
        s_pVertices[vertex++].Set(corner2 + positions[i], colour, u1, v1);
        s_pVertices[vertex++].Set(corner3 + positions[i], colour, u0, v1);
    }
    currentBuffer = (currentBuffer + 1) % BUFFER_COUNT;
    void* data = buffers[currentBuffer]->Lock();
    memcpy(data, s_pVertices, VERTEX_COUNT * sizeof(Vertex));
    buffers[currentBuffer]->Unlock();
}

void IntroStickers::Render() {
    if (fade <= 0.0f || AppMain::GetCreditsActive())
        return;
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.0f, 0.0f, 0.0f)), 1.0f);
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::GENERIC_VERTEX_TEX_SKY_BOX);
    info->paramTable->Set(ParamTable::kTex, texture);
    info->program->Enable();
    Shaders::SetProgramConstants(info);
    buffers[currentBuffer]->Enable(0, binding, 0);
    glDrawArrays(GL_TRIANGLES, 0, VERTEX_COUNT);
    GenericMesh::m_metricsIndexCount += VERTEX_COUNT;
    GenericMesh::m_metricsMeshCount++;
    glEnable(GL_CULL_FACE);
}
