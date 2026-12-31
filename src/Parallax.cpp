#include "Parallax.h"

#include <GLES2/gl2.h>
#include <stdio.h>
#include <string.h>

#include "BufferObject.h"
#include "Engine.h"
#include "GenericMesh.h"
#include "Shaders.h"
#include "Texture.h"
#include "Vectormath.h"
#include "VertexFormat.h"

namespace AppMain { float GetCameraFov(); }
namespace Resource { const char* GetTextureExt(); }

/** One corner of the background, with its place in each of the four pictures. */
struct ParallaxVertex {
    FVec3 position;
    FVec2 texcoord0, texcoord1, texcoord2, texcoord3;

    VERTEX_FORMAT_BEGIN
    VERTEX_FIELD(FVec3, position)
    VERTEX_FIELD(FVec2, texcoord0)
    VERTEX_FIELD(FVec2, texcoord1)
    VERTEX_FIELD(FVec2, texcoord2)
    VERTEX_FIELD(FVec2, texcoord3)
    VERTEX_FORMAT_END

    ParallaxVertex() {}
};

using Vectormath::Aos::Matrix4;
using Vectormath::Aos::Vector4;

enum { MAX_VERTICES = 16 };

bool Parallax::g_bInitialised;
u32 Parallax::g_binding;
ParallaxVertex g_workBuffer[MAX_VERTICES];
int g_currentVertex;

void Parallax::Init() {
    if (g_bInitialised)
        return;
    g_bInitialised = true;
    g_binding = GetVertexBinding<ParallaxVertex>(Shaders::GetProgram(Shaders::PARALLAX_VERTEX)->program);
}

/** Makes textures of the pictures that have arrived. */
void Parallax::CheckInitTextures() {
    for (int i = 0; i < LAYER_COUNT; i++) {
        if (!textures[i] && AsyncFile::IsReady(requests[i])) {
            textures[i] = new Texture(AsyncFile::GetData(requests[i]), AsyncFile::GetSize(requests[i]), false, NULL, 0,
                                      NULL, false);
            textures[i]->SetWrapU(true);
            textures[i]->SetWrapV(false);
            AsyncFile::Release(requests[i]);
        }
    }
}

Parallax::Parallax(const char* theme, bool alternative) {
    char path[256];
    Init();
    currentBuffer = 0;
    for (int i = 0; i < 3; i++) {
        buffers[i] = new VertexBuffer(MAX_VERTICES * sizeof(ParallaxVertex), true, NULL);
        SetVertexFormat<ParallaxVertex>(buffers[i]);
    }
    for (int i = 0; i < LAYER_COUNT; i++) {
        if (alternative)
            sprintf(path, "Textures/%sAlt/parallax%d.%s", theme, i, Resource::GetTextureExt());
        else
            sprintf(path, "Textures/%s/parallax%d.%s", theme, i, Resource::GetTextureExt());
        requests[i] = Resource::RequestFile(path, NULL, AsyncFile::PRIORITY_2);
        textures[i] = NULL;
    }
    scales[0] = 0.3f * 0.3f;
    scales[1] = 0.6f * 0.4f;
    scales[2] = 1.2f;
    scales[3] = 3.0f * 0.6f;
    aspect = 0.25f;
}

Parallax::~Parallax() {
    for (int i = 0; i < 3; i++) {
        if (buffers[i]) {
            delete buffers[i];
            buffers[i] = NULL;
        }
    }
    for (int i = 0; i < LAYER_COUNT; i++) {
        if (textures[i]) {
            delete textures[i];
            textures[i] = NULL;
        } else {
            AsyncFile::Cancel(requests[i]);
        }
    }
}

/** Adds a corner of the rectangle. Each layer shows what the line from the eye through that corner hits at its distance. */
void Parallax::AddVertex(const FVec3& position, const FVec3& eye, float scroll0, float scroll1, float scroll2,
                         float scroll3) {
    FVec3 direction = position - eye;
    float distance0 = (-100.0f - eye.z) / direction.z;
    float distance1 = (-50.0f - eye.z) / direction.z;
    float distance2 = (-8.0f - eye.z) / direction.z;
    float distance3 = (-5.0f - eye.z) / direction.z;
    float scale0 = scales[0], scale1 = scales[1], scale2 = scales[2], scale3 = scales[3];
    float narrow = aspect * 0.1f;
    ParallaxVertex& vertex = g_workBuffer[g_currentVertex++];
    vertex.position = eye + direction * distance3;
    float u0 = (eye.x + scroll0 + direction.x * distance0) * (scale0 * narrow);
    float v0 = (eye.y + direction.y * distance0) * (scale0 * 0.1f) + 0.5f;
    float u1 = (eye.x + scroll1 + direction.x * distance1) * (scale1 * narrow);
    float v1 = (eye.y + direction.y * distance1) * (scale1 * 0.1f) + 0.4f;
    float u2 = (eye.x + scroll2 + direction.x * distance2) * (scale2 * narrow);
    float v2 = (eye.y + direction.y * distance2) * (scale2 * 0.1f) + 0.1f;
    float u3 = (eye.x + scroll3 + direction.x * distance3) * (scale3 * narrow);
    float v3 = (eye.y + direction.y * distance3) * (scale3 * 0.1f) + 0.05f;
    vertex.texcoord0.x = u0;
    vertex.texcoord0.y = v0;
    vertex.texcoord1.x = u1;
    vertex.texcoord1.y = v1;
    vertex.texcoord2.x = u2;
    vertex.texcoord2.y = v2;
    vertex.texcoord3.x = u3;
    vertex.texcoord3.y = v3;
}

/** Draws the background. Its six corners lie 20 units in front of the camera and fill the screen. */
void Parallax::Render(const Matrix44& view, const FVec3& eye, float scroll0, float scroll1, float scroll2,
                      float scroll3) {
    CheckInitTextures();
    if (!textures[0] || !textures[1] || !textures[2] || !textures[3])
        return;
    textures[0]->SetWrapU(true);
    textures[1]->SetWrapU(true);
    textures[2]->SetWrapU(true);
    textures[3]->SetWrapU(true);
    textures[0]->SetWrapV(false);
    textures[1]->SetWrapV(false);
    textures[2]->SetWrapV(false);
    textures[3]->SetWrapV(false);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    AppMain::SetModelMatrix(Matrix4::Identity().ToMatrix44(), 1.0f);
    g_currentVertex = 0;
    float size = AppMain::GetCameraFov() * 0.03f;
    Matrix4 camera = OrthoInverse(Matrix4(view));
    float width = size * 16.0f, height = size * 9.0f;
    AddVertex(TransformPoint(camera, FVec3(-width, height, -20.0f)).GetXYZ(), eye, scroll0, scroll1, scroll2, scroll3);
    AddVertex(TransformPoint(camera, FVec3(width, -height, -20.0f)).GetXYZ(), eye, scroll0, scroll1, scroll2, scroll3);
    AddVertex(TransformPoint(camera, FVec3(width, height, -20.0f)).GetXYZ(), eye, scroll0, scroll1, scroll2, scroll3);
    AddVertex(TransformPoint(camera, FVec3(width, -height, -20.0f)).GetXYZ(), eye, scroll0, scroll1, scroll2, scroll3);
    AddVertex(TransformPoint(camera, FVec3(-width, height, -20.0f)).GetXYZ(), eye, scroll0, scroll1, scroll2, scroll3);
    AddVertex(TransformPoint(camera, FVec3(-width, -height, -20.0f)).GetXYZ(), eye, scroll0, scroll1, scroll2, scroll3);
    memcpy(buffers[currentBuffer]->Lock(), g_workBuffer, g_currentVertex * sizeof(ParallaxVertex));
    buffers[currentBuffer]->Unlock();
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::PARALLAX_VERTEX);
    ParamTable* parameters = info->paramTable;
    parameters->Set(ParamTable::kTex, textures[0]);
    parameters->Set(ParamTable::kTex1, textures[1]);
    parameters->Set(ParamTable::kTex2, textures[2]);
    parameters->Set(ParamTable::kTex3, textures[3]);
    info->program->Enable();
    Shaders::SetProgramConstants(info);
    buffers[currentBuffer]->Enable(0, g_binding, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glEnable(GL_CULL_FACE);
    GenericMesh::m_metricsIndexCount += 6;
    GenericMesh::m_metricsMeshCount++;
    currentBuffer = (currentBuffer + 1) % 3;
}
