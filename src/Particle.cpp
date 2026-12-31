#include "Particle.h"

#include <GLES2/gl2.h>
#include <arm_neon.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "BufferObject.h"
#include "GenericMesh.h"
#include "Shaders.h"
#include "Texture.h"

namespace AppMain {
float GetLogicalWidth();
float GetLogicalHeight();
}
namespace VeryRandom { u32 Get(); }

namespace Particle {
static inline float Random(float min, float max) {
    return min + (max - min) * ((VeryRandom::Get() & 0x7fff) * (1.0f / 32767.0f));
}

static u32 MakeBinding(Program* program) {
    u32 binding = program->GetAttributeIndex("position") & 15;
    binding |= (program->GetAttributeIndex("texcoord") & 15) << 4;
    binding |= (program->GetAttributeIndex("color") & 15) << 8;
    return binding;
}

void Manager::Init(int maxParticles, int maxParticles2D) {
    binding = MakeBinding(Shaders::GetProgram(Shaders::PARTICLE)->program);
    binding2D = MakeBinding(Shaders::GetProgram(Shaders::PARTICLE_2D)->program);
    int most = maxParticles2D > maxParticles ? maxParticles2D : maxParticles;
    indexBuffer = new IndexBuffer(most * 6 * sizeof(u16), false, NULL);
    u16* index = (u16*)indexBuffer->Lock();
    for (int i = 0; i < most; i++) {
        int vertex = i * 4;
        index[0] = vertex;
        index[1] = vertex + 1;
        index[2] = vertex + 3;
        index[3] = vertex + 1;
        index[4] = vertex + 2;
        index[5] = vertex + 3;
        index += 6;
    }
    indexBuffer->Unlock();
    for (int i = 0; i < 3; i++) {
        if (maxParticles > 0) {
            vertexBuffers[i] = new VertexBuffer(maxParticles * 4 * sizeof(Vertex3D), true, NULL);
            vertexBuffers[i]->attributeCount = 3;
            vertexBuffers[i]->stride = sizeof(Vertex3D);
            vertexBuffers[i]->format = VERTEX_FLOAT3 | VERTEX_FLOAT2 << 4 | VERTEX_FLOAT4 << 8;
        } else {
            vertexBuffers[i] = NULL;
        }
        if (maxParticles2D > 0) {
            vertexBuffers2D[i] = new VertexBuffer(maxParticles2D * 4 * sizeof(Vertex2D), true, NULL);
            vertexBuffers2D[i]->attributeCount = 3;
            vertexBuffers2D[i]->stride = sizeof(Vertex2D);
            vertexBuffers2D[i]->format = VERTEX_FLOAT2 | VERTEX_FLOAT2 << 4 | VERTEX_FLOAT4 << 8;
        } else {
            vertexBuffers2D[i] = NULL;
        }
    }
    if (maxParticles > 0) {
        particles = new Particle[most];
        for (int i = 0; i < most; i++)
            ListAdd(firstFree, &particles[i]);
        vertices = new Vertex3D[maxParticles * 4];
    } else {
        vertices = NULL;
    }
    if (maxParticles2D > 0)
        vertices2D = new Vertex2D[maxParticles2D * 4];
    else
        vertices2D = NULL;
}

template <class T> static inline void SafeDelete(T*& pointer) {
    if (pointer) {
        delete pointer;
        pointer = NULL;
    }
}

template <class T> static inline void SafeDeleteArray(T*& pointer) {
    if (pointer) {
        delete[] pointer;
        pointer = NULL;
    }
}

Manager::~Manager() {
    for (int i = 0; i < effectCount; i++) {
        delete effects[i];
        effects[i] = NULL;
    }
    SafeDelete(indexBuffer);
    for (int i = 0; i < 3; i++) {
        SafeDelete(vertexBuffers[i]);
        SafeDelete(vertexBuffers2D[i]);
    }
    SafeDeleteArray(particles);
    SafeDeleteArray(vertices);
    SafeDeleteArray(vertices2D);
}

/** Loads an effect and returns its number. */
u32 Manager::CreateEffect(const char* path) {
    Effect* effect = new Effect(this, path, texture);
    u32 number = effectCount++;
    effects[number] = effect;
    if (effect->params.additive) {
        effect->next = firstAdditive;
        firstAdditive = effect;
    } else {
        effect->next = firstAlpha;
        firstAlpha = effect;
    }
    return number;
}

/** Finds the effects that others start, by name. */
void Manager::UpdateDependencies() {
    for (int i = 0; i < effectCount; i++) {
        Effect* effect = effects[i];
        if (effect->params.hasDependency > 0) {
            for (int j = 0; j < effectCount; j++) {
                if (effects[j]->params.unknown24 == effect->params.dependencyName) {
                    effect->params.dependency = j;
                    break;
                }
            }
        }
    }
}

bool Manager::Add(u32 effect, const FVec3& position, const FVec3& velocity, int count) {
    return effects[effect]->Add(position, velocity, count);
}

bool Manager::Add(u32 effect, const FVec3& position, int count) {
    return effects[effect]->Add(position, FVec3(0.0f, 0.0f, 0.0f), count);
}

bool Manager::Add2D(u32 effect, const FVec2& position, const FVec2& velocity, int count) {
    return effects[effect]->Add2D(position, velocity, count);
}

bool Manager::Add2D(u32 effect, const FVec2& position, int count) {
    return effects[effect]->Add2D(position, FVec2(0.0f, 0.0f), count);
}

void Manager::Update(float deltaTime, const Matrix44& view, float scrollX) {
    float32x4_t row2 = vld1q_f32(view.m[2]);
    float32x4_t row1 = vld1q_f32(view.m[1]);
    float32x4_t row0 = vld1q_f32(view.m[0]);
    FVec3 right(vgetq_lane_f32(row0, 0), vgetq_lane_f32(row1, 0), vgetq_lane_f32(row2, 0));
    FVec3 up(vgetq_lane_f32(row0, 1), vgetq_lane_f32(row1, 1), vgetq_lane_f32(row2, 1));
    FVec3 forward(vgetq_lane_f32(row0, 2), vgetq_lane_f32(row1, 2), vgetq_lane_f32(row2, 2));
    additiveCount = 0;
    alphaCount = 0;
    additiveCount2D = 0;
    alphaCount2D = 0;
    for (Effect* effect = firstAdditive; effect; effect = effect->next)
        effect->Update(deltaTime, right, up, forward, scrollX);
    for (Effect* effect = firstAlpha; effect; effect = effect->next)
        effect->Update(deltaTime, right, up, forward, scrollX);
    if (vertexBuffers[currentBuffer] && vertexCount) {
        void* data = vertexBuffers[currentBuffer]->Lock();
        memcpy(data, vertices, vertexCount * sizeof(Vertex3D));
        vertexBuffers[currentBuffer]->Unlock();
    }
    if (vertexBuffers2D[currentBuffer] && vertexCount2D) {
        void* data = vertexBuffers2D[currentBuffer]->Lock();
        memcpy(data, vertices2D, vertexCount2D * sizeof(Vertex2D));
        vertexBuffers2D[currentBuffer]->Unlock();
    }
}

void Manager::Reset() {
    for (Effect* effect = firstAdditive; effect; effect = effect->next)
        effect->Reset();
    for (Effect* effect = firstAlpha; effect; effect = effect->next)
        effect->Reset();
}

/** Removes all particles. */
void Effect::Reset() {
    Particle* particle = first;
    while (particle) {
        Particle* following = particle->next;
        ListRemove(first, particle);
        ListAdd(manager->firstFree, particle);
        particle = following;
    }
}

static inline void DrawIndices(int first, int count, GLenum destinationFactor) {
    glBlendFunc(GL_SRC_ALPHA, destinationFactor);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, (const void*)(first * sizeof(u16)));
    GenericMesh::m_metricsIndexCount += count;
    GenericMesh::m_metricsMeshCount++;
}

void Manager::Render() {
    if (texture && vertexBuffers[currentBuffer]) {
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::PARTICLE);
        info->paramTable->Set(ParamTable::kTex, texture);
        info->program->Enable();
        Shaders::SetProgramConstants(info);
        vertexBuffers[currentBuffer]->Enable(0, binding, 0);
        indexBuffer->Enable();
        int additiveIndices = additiveCount * 6;
        int alphaIndices = alphaCount * 6;
        if (alphaIndices > 0)
            DrawIndices(additiveIndices, alphaIndices, GL_ONE_MINUS_SRC_ALPHA);
        if (additiveIndices > 0)
            DrawIndices(0, additiveIndices, GL_ONE);
        glDisable(GL_BLEND);
        vertexCount = 0;
    }
}

void Manager::Advance() { currentBuffer = (currentBuffer + 1) % 3u; }

void Manager::Render2D() {
    if (texture && vertexBuffers2D[currentBuffer]) {
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
        glBlendEquation(GL_FUNC_ADD);
        Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::PARTICLE_2D);
        ParamTable* parameters = info->paramTable;
        parameters->Set(ParamTable::kTex, texture);
        FVec4 scaleBias(2.0f / AppMain::GetLogicalWidth(), -2.0f / AppMain::GetLogicalHeight(), -1.0f, 1.0f);
        parameters->Set(ParamTable::kScaleBias2D, &scaleBias);
        info->program->Enable();
        Shaders::SetProgramConstants(info);
        vertexBuffers2D[currentBuffer]->Enable(0, binding2D, 0);
        indexBuffer->Enable();
        int additiveIndices = additiveCount2D * 6;
        int alphaIndices = alphaCount2D * 6;
        if (alphaIndices > 0)
            DrawIndices(additiveIndices, alphaIndices, GL_ONE_MINUS_SRC_ALPHA);
        if (additiveIndices > 0)
            DrawIndices(0, additiveIndices, GL_ONE);
        glDisable(GL_BLEND);
        vertexCount2D = 0;
    }
}

/** Starts some particles. Returns false when no more are free. */
bool Effect::Add(const FVec3& position, const FVec3& velocity, int count) {
    int frameCount = params.columns * params.rows;
    if (params.randomFrame == 0)
        frameCount = 1;
    for (int i = 0; i < count; i++) {
        Particle* particle = manager->Allocate();
        if (!particle)
            return false;
        float lifetime = Random(params.lifetimeMin, params.lifetimeMax);
        FVec3 speed;
        FVec3 start = position;
        float speedMax = params.speedMax, speedMin = params.speedMin;
        float radiusMax = params.radiusMax, radiusMin = params.radiusMin;
        if (params.shape == 1) {
            GenerateBoxVectors(speed, start, speedMin, speedMax, radiusMin, radiusMax);
            start.x += position.x;
            start.y += position.y;
            start.z += position.z;
        } else {
            FVec3 direction(Random(-1.0f, 1.0f), Random(-1.0f, 1.0f), 0.0f);
            float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
            direction.x /= length;
            direction.y /= length;
            direction.z /= length;
            float distanceSpeed = Random(speedMin, speedMax);
            float radius = Random(radiusMin, radiusMax);
            speed.x = direction.x * distanceSpeed;
            speed.y = direction.y * distanceSpeed;
            speed.z = direction.z * distanceSpeed;
            start.x = direction.x * radius;
            start.y = direction.y * radius;
            start.z = direction.z * radius;
            start = FVec3(position.x + start.x, position.y + start.y, position.z + start.z);
        }
        float rotation = 0.0f;
        if (params.randomRotation)
            rotation = Random(0.0f, 360.0f);
        float rotationSpeed = 0.0f;
        if (params.rotationSpeedMin != 0.0f || params.rotationSpeedMax != 0.0f)
            rotationSpeed = Random(params.rotationSpeedMin, params.rotationSpeedMax);
        particle->is2D = 0;
        particle->position = start;
        particle->size = Random(params.sizeMin, params.sizeMax);
        particle->velocity.x = params.velocity.x + speed.x + velocity.x;
        particle->velocity.y = params.velocity.y + speed.y + velocity.y;
        particle->velocity.z = params.velocity.z + speed.z + velocity.z;
        particle->age = 0.0f;
        particle->rotation = rotation;
        particle->rotationSpeed = rotationSpeed;
        particle->unknown2c = 0.0f;
        particle->recipLifetime = 1.0f / lifetime;
        particle->startColour = params.colour;
        particle->colour = params.colour;
        particle->frame = rand() % frameCount;
        ListAdd(first, particle);
    }
    return true;
}

bool Effect::Add2D(const FVec2& position, const FVec2& velocity, int count) {
    int frameCount = params.columns * params.rows;
    if (params.randomFrame == 0)
        frameCount = 1;
    for (int i = 0; i < count; i++) {
        Particle* particle = manager->Allocate();
        if (!particle)
            return false;
        float lifetime = Random(params.lifetimeMin, params.lifetimeMax);
        FVec3 speed;
        FVec3 start(position.x, position.y, 0.0f);
        float speedMax = params.speedMax, speedMin = params.speedMin;
        float radiusMax = params.radiusMax, radiusMin = params.radiusMin;
        if (params.shape == 1) {
            GenerateBoxVectors2D(speed, start, speedMin, speedMax, radiusMin, radiusMax);
            start.x += position.x;
            start.y += position.y;
            start.z += 0.0f;
        } else {
            FVec3 direction(Random(-1.0f, 1.0f), Random(-1.0f, 1.0f), 0.0f);
            float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
            direction.x /= length;
            direction.y /= length;
            direction.z /= length;
            float distanceSpeed = Random(speedMin, speedMax);
            float radius = Random(radiusMin, radiusMax);
            speed.x = direction.x * distanceSpeed;
            speed.y = direction.y * distanceSpeed;
            speed.z = direction.z * distanceSpeed;
            start.x = direction.x * radius;
            start.y = direction.y * radius;
            start.z = direction.z * radius;
            start.x += position.x;
            start.y += position.y;
            start.z += 0.0f;
        }
        float rotation = 0.0f;
        if (params.randomRotation)
            rotation = Random(0.0f, 360.0f);
        float rotationSpeed = 0.0f;
        if (params.rotationSpeedMin != 0.0f || params.rotationSpeedMax != 0.0f)
            rotationSpeed = Random(params.rotationSpeedMin, params.rotationSpeedMax);
        particle->is2D = 1;
        particle->position.x = start.x;
        particle->position.y = start.y;
        particle->position.z = 0.0f;
        particle->size = Random(params.sizeMin, params.sizeMax);
        particle->velocity.x = params.velocity.x + speed.x + velocity.x;
        particle->velocity.y = params.velocity.y + speed.y + velocity.y;
        particle->velocity.z = params.velocity.z + speed.z + 0.0f;
        particle->age = 0.0f;
        particle->rotation = rotation;
        particle->rotationSpeed = rotationSpeed;
        particle->unknown2c = 0.0f;
        particle->recipLifetime = 1.0f / lifetime;
        particle->startColour = params.colour;
        particle->colour = params.colour;
        particle->frame = rand() % frameCount;
        ListAdd(first, particle);
    }
    return true;
}

void Effect::GenerateBoxVectors2D(FVec3& outSpeed, FVec3& outOffset, float speedMin, float speedMax, float radiusMin,
                                  float radiusMax) {
    float x = Random(0.0f, 1.0f);
    float y = Random(0.0f, 1.0f);
    outSpeed.x = (speedMax - speedMin) * x + speedMin;
    outSpeed.y = (speedMax - speedMin) * y + speedMin;
    outSpeed.z = 0.0f;
    outOffset.x = (radiusMax - radiusMin) * x + radiusMin;
    outOffset.y = (radiusMax - radiusMin) * y + radiusMin;
    outOffset.z = 0.0f;
    if (VeryRandom::Get() & 1) {
        outSpeed.x = -outSpeed.x;
        outOffset.x = -outOffset.x;
    }
    if (VeryRandom::Get() & 1) {
        outSpeed.y = -outSpeed.y;
        outOffset.y = -outOffset.y;
    }
}

void Effect::GenerateBoxVectors(FVec3& outSpeed, FVec3& outOffset, float speedMin, float speedMax, float radiusMin,
                                float radiusMax) {
    float x = Random(0.0f, 1.0f);
    float y = Random(0.0f, 1.0f);
    float z = Random(0.0f, 1.0f);
    outSpeed.x = (speedMax - speedMin) * x + speedMin;
    outSpeed.y = (speedMax - speedMin) * y + speedMin;
    outSpeed.z = (speedMax - speedMin) * z + speedMin;
    outOffset.x = (radiusMax - radiusMin) * x + radiusMin;
    outOffset.y = (radiusMax - radiusMin) * y + radiusMin;
    outOffset.z = (radiusMax - radiusMin) * z + radiusMin;
    if (VeryRandom::Get() & 1) {
        outSpeed.x = -outSpeed.x;
        outOffset.x = -outOffset.x;
    }
    if (VeryRandom::Get() & 1) {
        outSpeed.y = -outSpeed.y;
        outOffset.y = -outOffset.y;
    }
    if (VeryRandom::Get() & 1) {
        outSpeed.z = -outSpeed.z;
        outOffset.z = -outOffset.z;
    }
}
}
