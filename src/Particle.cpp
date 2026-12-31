#include "Particle.h"

#include <GLES2/gl2.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "BufferObject.h"
#include "GenericMesh.h"
#include "Shaders.h"
#include "Texture.h"
#include "Vectormath.h"

namespace AppMain {
float GetLogicalWidth();
float GetLogicalHeight();
}

#define DEGREES_TO_RADIANS (3.14159f / 180.0f)

namespace Particle {
void Manager::Init(int maxParticles, int maxParticles2D) {
    binding = GetVertexBinding<Vertex3D>(Shaders::GetProgram(Shaders::PARTICLE)->program);
    binding2D = GetVertexBinding<Vertex2D>(Shaders::GetProgram(Shaders::PARTICLE_2D)->program);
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
            SetVertexFormat<Vertex3D>(vertexBuffers[i]);
        } else {
            vertexBuffers[i] = NULL;
        }
        if (maxParticles2D > 0) {
            vertexBuffers2D[i] = new VertexBuffer(maxParticles2D * 4 * sizeof(Vertex2D), true, NULL);
            SetVertexFormat<Vertex2D>(vertexBuffers2D[i]);
        } else {
            vertexBuffers2D[i] = NULL;
        }
    }
    if (maxParticles > 0) {
        particles = new Particle[most];
        for (int i = 0; i < most; i++)
            ListAdd(firstFree, &particles[i]);
    }
    if (maxParticles > 0)
        vertices = new Vertex3D[maxParticles * 4];
    else
        vertices = NULL;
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
    for (int i = 0; i < effectCount; i++)
        SafeDelete(effects[i]);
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
        if (effect->params.spawnCount > 0) {
            for (int j = 0; j < effectCount; j++) {
                if (effects[j]->params.effectName == effect->params.spawnEffectName) {
                    effect->params.spawnEffect = j;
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
    Vectormath::Aos::Matrix4 matrix(view);
    FVec3 right(matrix.rows[0].GetX(), matrix.rows[1].GetX(), matrix.rows[2].GetX());
    FVec3 up(matrix.rows[0].GetY(), matrix.rows[1].GetY(), matrix.rows[2].GetY());
    FVec3 forward(matrix.rows[0].GetZ(), matrix.rows[1].GetZ(), matrix.rows[2].GetZ());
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

/** Moves the particles of this effect and makes the rectangles to draw them. The three directions are those of the camera. */
void Effect::Update(float deltaTime, const FVec3& right, const FVec3& up, const FVec3& forward, float scrollX) {
    int frameCount = params.spriteFrames.count;
    Particle* particle = first;
    float frames = frameCount;
    int lastFrame = frameCount - 1;
    float fadeStart = 1.0f - params.fade;
    float fadeSpeed = 1.0f;
    if (deltaTime == 0.0f)
        fadeSpeed = 0.0f;
    else if (params.fade > 0.0f)
        fadeSpeed = 1.0f / params.fade;
    bool rotates = false;
    if (params.rotationSpeedMin != 0.0f || params.rotationSpeedMax != 0.0f || params.randomRotation)
        rotates = true;
    int count = 0, count2D = 0;
    while (particle) {
        Particle* following = particle->next;
        particle->age += deltaTime;
        particle->lifePart += particle->recipLifetime * deltaTime;
        if (particle->lifePart >= 1.0f)
            particle->lifePart = 1.0f;
        if (particle->lifePart >= 1.0f) {
            if (params.spawnCount > 0) {
                if (particle->is2D & 1)
                    manager->Add2D(params.spawnEffect, FVec2(particle->position.x, particle->position.y),
                                   FVec2(particle->velocity.x, particle->velocity.y), params.spawnCount);
                else
                    manager->Add(params.spawnEffect, particle->position, particle->velocity, params.spawnCount);
            }
            ListRemove(first, particle);
            ListAdd(manager->firstFree, particle);
            particle = following;
            continue;
        }

        float drag = params.airResistance * deltaTime;
        particle->position.x += scrollX;
        FVec3 old = particle->position;
        particle->velocity -= particle->velocity * drag;
        particle->velocity.y = params.gravity * deltaTime + particle->velocity.y;
        particle->position += particle->velocity * deltaTime;
        if (params.fade > 0.0f) {
            float fade = (particle->lifePart - fadeStart) * fadeSpeed;
            fade = fade > 1.0f ? 1.0f : fade;
            particle->colour.w = particle->startColour.w * (1.0f - (fade < 0.0f ? 0.0f : fade));
        }
        int frame = 0;
        if (params.loop > 0) {
            frame = ((int)(particle->age * params.framesPerSecond) + particle->frame) % frameCount;
        } else if (frameCount > 1) {
            frame = (int)(particle->lifePart * frames);
            if (frame >= lastFrame)
                frame = lastFrame;
        }
        if (params.wrapX > 0) {
            if (particle->position.x < manager->areaMin.x)
                particle->position.x += manager->areaSize.x;
            if (particle->position.x > manager->areaMax.x)
                particle->position.x -= manager->areaSize.x;
        }
        if (params.wrapY > 0) {
            if (particle->position.y < manager->areaMin.y)
                particle->position.y += manager->areaSize.y;
            if (particle->position.y > manager->areaMax.y)
                particle->position.y -= manager->areaSize.y;
        }

        float size = particle->size;
        if (!(particle->is2D & 1)) {
            int start = manager->vertexCount;
            manager->vertexCount += 4;
            Vertex3D* vertex = &manager->vertices[start];
            vertex[0].colour = particle->colour;
            vertex[1].colour = particle->colour;
            vertex[2].colour = particle->colour;
            vertex[3].colour = particle->colour;
            vertex[0].uv = params.spriteFrames.frames[frame].uv[0];
            vertex[1].uv = params.spriteFrames.frames[frame].uv[1];
            vertex[2].uv = params.spriteFrames.frames[frame].uv[2];
            vertex[3].uv = params.spriteFrames.frames[frame].uv[3];
            if (params.stretch > 0.0f) {
                FVec3 step = particle->position - old;
                FVec3 side(forward.y * step.z - forward.z * step.y, forward.z * step.x - forward.x * step.z,
                           forward.x * step.y - forward.y * step.x);
                side = side / sqrtf(side.x * side.x + side.y * side.y + side.z * side.z) * size;
                FVec3 tip = particle->position + step * params.stretch;
                vertex[0].position = tip - side;
                vertex[1].position = tip + side;
                vertex[2].position = particle->position + side;
                vertex[3].position = particle->position - side;
            } else if (rotates) {
                float angle = (particle->rotation + particle->age * particle->rotationSpeed) * DEGREES_TO_RADIANS;
                FVec2 axisX = Rotate(FVec2(1.0f, 0.0f), angle);
                FVec2 axisY = Rotate(FVec2(0.0f, 1.0f), angle);
                vertex[0].position = particle->position + right * ((axisY.x - axisX.x) * size) +
                                     up * ((axisY.y - axisX.y) * size);
                vertex[1].position = particle->position + right * ((axisX.x + axisY.x) * size) +
                                     up * ((axisX.y + axisY.y) * size);
                vertex[2].position = particle->position + right * ((axisX.x - axisY.x) * size) +
                                     up * ((axisX.y - axisY.y) * size);
                vertex[3].position = particle->position + right * ((-axisX.x - axisY.x) * size) +
                                     up * ((-axisX.y - axisY.y) * size);
            } else {
                vertex[0].position = particle->position + up * size - right * size;
                vertex[1].position = particle->position + up * size + right * size;
                vertex[2].position = particle->position - up * size + right * size;
                vertex[3].position = particle->position - up * size - right * size;
            }
            count++;
        } else {
            int start = manager->vertexCount2D;
            manager->vertexCount2D += 4;
            /* MATCHING AID (not original code): goes through the first field, so that the address is worked out once. */
            Vertex2D* vertex = (Vertex2D*)&manager->vertices2D[start].position;
            vertex[0].colour = particle->colour;
            vertex[1].colour = particle->colour;
            vertex[2].colour = particle->colour;
            vertex[3].colour = particle->colour;
            vertex[0].uv = params.spriteFrames.frames[frame].uv[0];
            vertex[1].uv = params.spriteFrames.frames[frame].uv[1];
            vertex[2].uv = params.spriteFrames.frames[frame].uv[2];
            vertex[3].uv = params.spriteFrames.frames[frame].uv[3];
            FVec2 position(particle->position.x, particle->position.y);
            if (params.stretch > 0.0f) {
                FVec3 step = particle->position - old;
                FVec3 side(forward.y * step.z - forward.z * step.y, forward.z * step.x - forward.x * step.z,
                           forward.x * step.y - forward.y * step.x);
                side = side / sqrtf(side.x * side.x + side.y * side.y + side.z * side.z) * size;
                FVec3 tip = particle->position + step * params.stretch;
                vertex[0].position = FVec2(tip.x - side.x, tip.y - side.y);
                vertex[1].position = FVec2(tip.x + side.x, tip.y + side.y);
                vertex[2].position = FVec2(position.x + side.x, position.y + side.y);
                vertex[3].position = FVec2(position.x - side.x, position.y - side.y);
            } else if (rotates) {
                float angle = (particle->rotation + particle->age * particle->rotationSpeed) * DEGREES_TO_RADIANS;
                FVec2 axisX = Rotate(FVec2(1.0f, 0.0f), angle) * size;
                FVec2 axisY = Rotate(FVec2(0.0f, 1.0f), angle) * size;
                vertex[0].position = position - axisY - axisX;
                vertex[1].position = position - axisY + axisX;
                vertex[2].position = position + axisY + axisX;
                vertex[3].position = position + axisY - axisX;
            } else {
                FVec2 axisX = FVec2(1.0f, 0.0f) * size;
                FVec2 axisY = FVec2(0.0f, 1.0f) * size;
                vertex[0].position = position - axisY - axisX;
                vertex[1].position = position - axisY + axisX;
                vertex[2].position = position + axisY + axisX;
                vertex[3].position = position + axisY - axisX;
            }
            count2D++;
        }
        particle = following;
    }
    if (params.additive) {
        manager->additiveCount += count;
        manager->additiveCount2D += count2D;
    } else {
        manager->alphaCount += count;
        manager->alphaCount2D += count2D;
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
    if (count > 0) {
        glBlendFunc(GL_SRC_ALPHA, destinationFactor);
        glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, (const void*)(first * sizeof(u16)));
        GenericMesh::m_metricsIndexCount += count;
        GenericMesh::m_metricsMeshCount++;
    }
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
        int additive = additiveCount * 6, alpha = alphaCount * 6;
        DrawIndices(additive, alpha, GL_ONE_MINUS_SRC_ALPHA);
        DrawIndices(0, additive, GL_ONE);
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
        int additive = additiveCount2D * 6, alpha = alphaCount2D * 6;
        DrawIndices(additive, alpha, GL_ONE_MINUS_SRC_ALPHA);
        DrawIndices(0, additive, GL_ONE);
        glDisable(GL_BLEND);
        vertexCount2D = 0;
    }
}
}
