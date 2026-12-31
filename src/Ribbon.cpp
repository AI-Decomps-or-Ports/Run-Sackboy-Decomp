#include "Ribbon.h"

#include <GLES2/gl2.h>
#include <string.h>

#include "BufferObject.h"
#include "GenericMesh.h"
#include "Shaders.h"

Ribbon::Ribbon(int sections, Texture* ribbonTexture) {
    texture = ribbonTexture;
    isFirstSection = true;
    currentBuffer = 0;
    sectionCount = sections + 1;
    vertices = new Vertex[sectionCount * 2];
    velocities = new FVec3[sectionCount * 2];
    Program* program = Shaders::GetProgram(Shaders::GENERIC_VERTEX_TEX_SKY_BOX)->program;
    u32 attributes = program->GetAttributeIndex("position") & 15;
    attributes |= (program->GetAttributeIndex("texcoord") & 15) << 4;
    attributes |= (program->GetAttributeIndex("color") & 15) << 8;
    binding = attributes;
    for (int i = 0; i < 3; i++) {
        buffers[i] = new VertexBuffer(sectionCount * 2 * sizeof(Vertex), true, NULL);
        buffers[i]->attributeCount = 3;
        buffers[i]->stride = sizeof(Vertex);
        buffers[i]->format = VERTEX_FLOAT3 | VERTEX_FLOAT2 << 4 | VERTEX_UBYTE4N << 8;
    }
    for (int i = 0; i < sectionCount * 2; i++) {
        vertices[i].position.x = 0.0f;
        vertices[i].position.y = 0.0f;
        vertices[i].position.z = 0.0f;
        vertices[i].uv.x = 0.0f;
        vertices[i].uv.y = 0.0f;
        vertices[i].colour.Set(0);
        velocities[i].x = 0.0f;
        velocities[i].y = 0.0f;
        velocities[i].z = 0.0f;
    }
    alphaStep = 256 / sections;
}

Ribbon::~Ribbon() {
    delete[] vertices;
    delete[] velocities;
    for (int i = 0; i < 3; i++)
        delete buffers[i];
}

/** Moves all sections one place towards the start, and puts a new one at the end. */
void Ribbon::AddSection(const FVec3& left, const FVec3& right, const FVec3& leftVelocity, const FVec3& rightVelocity,
                        u32 colour) {
    int count = sectionCount * 2;
    int last = count - 2;
    for (int i = 0; i < last; i++) {
        vertices[i] = vertices[i + 2];
        velocities[i] = velocities[i + 2];
        vertices[i].position.x += velocities[i].x;
        vertices[i].position.y += velocities[i].y;
        vertices[i].position.z += velocities[i].z;
        vertices[i].colour.m[3] = (i >> 1) * alphaStep;
    }
    vertices[last].position = left;
    vertices[count - 1].position = right;
    Vertex& leftVertex = vertices[last];
    Vertex& rightVertex = vertices[count - 1];
    leftVertex.uv.x = 0.0f;
    leftVertex.uv.y = 0.0f;
    rightVertex.uv.x = 1.0f;
    rightVertex.uv.y = 0.0f;
    if (isFirstSection) {
        isFirstSection = false;
        leftVertex.colour.Set(colour & 0xffffff);
        rightVertex.colour.Set(colour & 0xffffff);
    } else {
        leftVertex.colour.Set(colour | 0xff000000);
        rightVertex.colour.Set(colour | 0xff000000);
    }
    velocities[last] = leftVelocity;
    velocities[count - 1] = rightVelocity;
}

void Ribbon::Translate(const FVec3& offset) {
    if (sectionCount > 1) {
        Vertex* vertex = vertices;
        int count = sectionCount * 2;
        for (int i = 0; i < count; i++) {
            vertex->position.x += offset.x;
            vertex->position.y += offset.y;
            vertex->position.z += offset.z;
            vertex++;
        }
    }
}

void Ribbon::Render() {
    buffers[currentBuffer]->Fill(vertices);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::GENERIC_VERTEX_TEX_SKY_BOX);
    ParamTable* parameters = info->paramTable;
    info->program->Enable();
    parameters->Set(ParamTable::kTex, texture);
    buffers[currentBuffer]->Enable(0, binding, 0);
    Shaders::SetProgramConstants(info);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, sectionCount * 2);
    glDisable(GL_BLEND);
    GenericMesh::m_metricsIndexCount += sectionCount * 2;
    GenericMesh::m_metricsMeshCount++;
    currentBuffer = (currentBuffer + 1) % 3;
    glEnable(GL_CULL_FACE);
}
