#include "Prefab.h"

#include <GLES2/gl2.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Player.h"
#include "PlayerState.h"
#include "Stickers.h"
#include "World.h"

Prefab* Prefab::g_pFirstPending;
TileManager TileManager::g_tileManager;
PropManager PropManager::g_propManager;

/** Whether a picture is there; it may still be loading in the background. */
inline bool IsLoaded(const Texture* texture) { return texture->id || texture->depthId; }

/** Index of a path that is in use already, or -1. */
inline int TileManager::Find(u32 hash) const {
    for (u32 i = 0; i < 256; i++)
        if (hashes[i] == hash)
            return i;
    return -1;
}

/** Loads a picture, unless it is loaded already. */
int TileManager::Add(const char* path, bool async) {
    u32 hash = StringCrc32(path);
    int index = Find(hash);
    if (index != -1) {
        references[index]++;
        return index;
    }
    for (u32 i = 0; i < 256; i++) {
        if (!references[i]) {
            textures[i] = Resource::LoadTexture(path, async, false);
            textures[i]->SetWrapU(true);
            textures[i]->SetWrapV(true);
            references[i] = 1;
            hashes[i] = hash;
            return i;
        }
    }
    return -1;
}

/** Finishes one of the prefabs whose file has been loaded. */
void Prefab::UpdateAsync() {
    for (Prefab* prefab = g_pFirstPending; prefab;) {
        Prefab* next = prefab->nextPending;
        if (prefab->pending && AsyncFile::IsReady(prefab->request) == true) {
            char* data = AsyncFile::GetData(prefab->request);
            u32 size = AsyncFile::GetSize(prefab->request);
            prefab->pending = false;
            Pak::File file(data, size);
            prefab->Init(&file, prefab->x, prefab->alternative, true, prefab->keepBackup);
            AsyncFile::Release(prefab->request);
            prefab->RemovePending();
            return;
        }
        prefab = next;
    }
}

/** Puts every prop back as it was at the start, for another try at the tutorial. */
void Prefab::RestorePropsFromBackup() {
    if (propsBackup) {
        for (u32 i = 0; i < propCount; i++) {
            if (props[i].sound) {
                props[i].sound->Stop();
                props[i].sound = 0;
            }
        }
        memcpy(props, propsBackup, propCount * sizeof(Prop));
    }
}

Texture* Prefab::GetElectricTexture() {
    Texture* texture = TileManager::g_tileManager.textures[electricTile];
    return IsLoaded(texture) ? texture : 0;
}

Texture* Prefab::GetElectricTextureUV() {
    Texture* texture = TileManager::g_tileManager.textures[electricUvTile];
    return IsLoaded(texture) ? texture : 0;
}

/** Reads a prop from a prefab file. */
void Prop::InitState(Pak::File* file, PrefabPropBehaviourData* behaviours, PrefabPropActivateData* activates, Prefab* owner) {
    memset(this, 0, sizeof(Prop));
    file->Read(this, 40);
    prefab = owner;
    position = FVec3(baseX, baseY, baseZ);
    rotation = baseRotation;
    phase = 0.0f;
    unknown68 = 0.0f;
    visible = true;
    unknown74 = 0.0f;
    behaviour = 0;
    behaviour2 = 0;
    activate = 0;
    unknown8c = false;
    unknown8a = false;
    unknown8b = false;
    active = false;
    unknown87 = false;
    released = false;
    unknown89 = false;
    rippleIndex = 255;
    firstChild = -1;
    nextSibling = -1;
    unknown78 = -1;
    unknown7a = -1;
    if (flags & PROP_FLAG_BEHAVIOUR) {
        behaviour = &behaviours[behaviourIndex];
        behaviour2 = &behaviours[behaviourIndex2];
    }
    if (flags & PROP_FLAG_ACTIVATE)
        activate = &activates[activateIndex];
    if (flags & PROP_FLAG_RANDOM_PHASE)
        phase = VeryRandom::GetRange(0.0f, 1.0f);
    scale = baseScale;
    radius = scale * unknown18 * 0.05f;
    unknown64 = 1.0f;
    sound = 0;
}

/** Height of a wall between two places, looking for a surface that y is inside of. */
float Prefab::GetCollisionPosH(float prefabX, float fromX, float toX, float y, int& outSurface) {
    if (pending)
        return -10000.0f;
    float from = fromX - prefabX;
    float to = toX - prefabX;
    if ((from < 0.0f && to < 0.0f) || (from > width && to > width))
        return -1.0f;
    int step = (int)(from / stepWidth) + 1;
    int lastStep = (int)(to / stepWidth);
    float hit = -10000.0f;
    int surface = -1;
    for (; step < lastStep && surface == -1; step++) {
        for (int i = step; i != -1; i = surfaces[i].above) {
            if (surfaces[i].next >= 1 && surfaces[i].top < y && surfaces[i].bottom > y) {
                hit = (float)step * stepWidth;
                surface = surfaces[i].bottomSurface;
            }
        }
    }
    hit += prefabX;
    outSurface = surface;
    return hit;
}

/** Distance along a line to the first prop with any of some flags, and which side of it was hit; -10000 if there is none. */
float Prefab::GetCollisionPos(const FVec2& from, const FVec2& to, Prop*& outProp, BoxIntersection* outIntersection,
                              bool unknown, u32 flags) {
    if (pending)
        return -10000.0f;
    float gliderTime = AppMain::GetPlayer()->data.pickupTime[0];
    FVec2 localFrom = from;
    localFrom.x -= x;
    FVec2 localTo = to;
    localTo.x -= x;
    int side = 0;
    int nearest = -1;
    float distance = 1000000000.0f;
    for (u32 i = 0; i < propCount; i++) {
        if (props[i].visible && (gliderTime > 0.0f || !(props[i].flags & PROP_FLAG_ONLY_GLIDING)) &&
            (props[i].flags & flags)) {
            FVec2 hit;
            int hitSide = props[i].RayTest(localFrom, localTo, hit);
            if (hitSide) {
                FVec2 way = hit - localFrom;
                float squared = way.x * way.x + way.y * way.y;
                if (squared < distance) {
                    distance = squared;
                    nearest = i;
                    side = hitSide;
                }
            }
        }
    }
    float result = -10000.0f;
    if (nearest != -1) {
        outProp = &props[nearest];
        result = sqrtf(distance);
        if (outProp && unknown) {
            PrefabPropBehaviourData* data = outProp->CurrentBehaviour();
            if (data && data->kind == BEHAVIOUR_BOUNCE_PAD) {
                if (side == 1)
                    outProp->unknown64 = 1.5f;
            } else {
                outProp = 0;
                result = -10000.0f;
            }
        }
    } else {
        outProp = 0;
    }
    if (outIntersection)
        *(int*)outIntersection = side;
    return result;
}

/** Releases the pictures and the buffers. */
PrefabMesh::~PrefabMesh() {
    TileManager::g_tileManager.Release(texture);
    if (blendIndexCount >= 1)
        TileManager::g_tileManager.Release(blendTexture);
    delete[] blendRangeStart;
    delete[] blendRangeEnd;
    delete[] rangeStart;
    delete[] rangeEnd;
    if (blendIndices) {
        delete blendIndices;
        blendIndices = 0;
    }
    if (vertices) {
        delete vertices;
        vertices = 0;
    }
    if (indices) {
        delete indices;
        indices = 0;
    }
}

/** Reads the mesh. Every step along the prefab has a range of triangles, so that only those on screen are drawn. */
void PrefabMesh::Init(Pak::File* file, int columns, bool alternative, bool async) {
    file->Read(this, 20);
    vertices = new VertexBuffer(vertexCount * 24, false, 0);
    indices = new IndexBuffer(indexCount * sizeof(u16), false, 0);
    blendIndices = 0;
    void* data = indices->Lock();
    file->Read(data, indexCount * sizeof(u16));
    indices->Unlock();
    blendRangeStart = 0;
    blendRangeEnd = 0;
    blendIndices = 0;
    rangeStart = new u16[columns];
    rangeEnd = new u16[columns];
    rangeCount = columns;
    file->Read(rangeStart, columns * sizeof(u16));
    file->Read(rangeEnd, columns * sizeof(u16));
    if (blendIndexCount >= 1) {
        blendIndices = new IndexBuffer(blendIndexCount * sizeof(u16), false, 0);
        data = blendIndices->Lock();
        file->Read(data, blendIndexCount * sizeof(u16));
        blendIndices->Unlock();
        blendRangeStart = new u16[columns];
        blendRangeEnd = new u16[columns];
        file->Read(blendRangeStart, columns * sizeof(u16));
        file->Read(blendRangeEnd, columns * sizeof(u16));
    }
    data = vertices->Lock();
    file->Read(data, vertexCount * 24);
    vertices->Unlock();
    vertices->attributeCount = 3;
    vertices->stride = 24;
    vertices->format = VERTEX_FLOAT3 | VERTEX_FLOAT2 << 4 | VERTEX_UBYTE4N << 8;
    Program* program = Shaders::GetProgram(Shaders::PREFAB_VERTEX_SIMPLE)->program;
    attributes = (program->GetAttributeIndex("position") & 15) | (program->GetAttributeIndex("texcoord") & 15) << 4 |
                 (program->GetAttributeIndex("color") & 15) << 8;
    char path[128];
    if (alternative == true) {
        sprintf(path, "TilesAlt/tile%d", tile);
        texture = TileManager::g_tileManager.Add(path, async);
        if (blendIndexCount >= 1) {
            sprintf(path, "SeamsAlt/seam%d", seam);
            blendTexture = TileManager::g_tileManager.Add(path, async);
        }
    } else {
        sprintf(path, "Tiles/tile%d", tile);
        texture = TileManager::g_tileManager.Add(path, async);
        if (blendIndexCount >= 1) {
            sprintf(path, "Seams/seam%d", seam);
            blendTexture = TileManager::g_tileManager.Add(path, async);
        }
    }
}

/** Draws the ground between two steps, and the seams over it. Tile 1 is electric and tile 43 is goo. */
void PrefabMesh::Render(int from, int to, bool electricDisabled) {
    from = from & ~63;
    if (from >= rangeCount)
        return;
    to = (to + 64) & ~63;
    if (to < 1)
        return;
    ParamTable* table = Shaders::GetProgram(Shaders::PREFAB_VERTEX_SIMPLE)->paramTable;
    Texture* picture = TileManager::g_tileManager.textures[texture];
    if (!IsLoaded(picture))
        return;
    table->Set(ParamTable::kTex, picture);
    int start = rangeStart[from];
    int end = to > rangeCount ? indexCount : rangeEnd[to - 1] * 3;
    int count = end - start * 3;
    if (count > 0) {
        Shaders::ProgramName name;
        if (tile == 1 && !electricDisabled)
            name = Shaders::PREFAB_VERTEX_ELECTRIC;
        else if (tile == 43)
            name = Shaders::PREFAB_VERTEX_GOO;
        else if (GetEnableShadowMap() == 1)
            name = Shaders::PREFAB_SHADOW_SIMPLE;
        else
            name = Shaders::PREFAB_VERTEX_SIMPLE;
        Shaders::ProgramInfo* info = Shaders::GetProgram(name);
        info->program->Enable();
        glDisable(GL_BLEND);
        Shaders::SetProgramConstants(info);
        vertices->Enable(0, attributes, 0);
        indices->Enable();
        glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, (void*)(start * 3 * sizeof(u16)));
        GenericMesh::m_metricsIndexCount += count;
        GenericMesh::m_metricsMeshCount++;
    }
    if (blendIndexCount >= 1) {
        Texture* blendPicture = TileManager::g_tileManager.textures[blendTexture];
        if (!IsLoaded(blendPicture))
            return;
        table->Set(ParamTable::kTex, blendPicture);
        int blendStart = blendRangeStart[from];
        int blendEnd = to > rangeCount ? blendIndexCount : blendRangeEnd[to - 1] * 3;
        int blendCount = blendEnd - blendStart * 3;
        if (blendCount > 0) {
            Shaders::ProgramName name;
            if (GetEnableShadowMap() == 1)
                name = Shaders::PREFAB_SHADOW_SIMPLE;
            else
                name = Shaders::PREFAB_VERTEX_SIMPLE;
            Shaders::ProgramInfo* info = Shaders::GetProgram(name);
            info->program->Enable();
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            Shaders::SetProgramConstants(info);
            vertices->Enable(0, attributes, 0);
            blendIndices->Enable();
            glDrawElements(GL_TRIANGLES, blendCount, GL_UNSIGNED_SHORT, (void*)(blendStart * 3 * sizeof(u16)));
            GenericMesh::m_metricsIndexCount += blendCount;
            GenericMesh::m_metricsMeshCount++;
        }
    }
}

/** ORIGINAL BEHAVIOR: one that is still loading only stops loading. */
Prefab::~Prefab() {
    if (pending) {
        AsyncFile::Cancel(request);
        RemovePending();
        return;
    }
    delete[] meshes;
    delete[] surfaces;
    delete[] props;
    delete[] propsBackup;
    delete[] activates;
    delete[] propOrder;
    delete[] behaviours;
    TileManager::g_tileManager.Release(gooTile);
    TileManager::g_tileManager.Release(electricTile);
    TileManager::g_tileManager.Release(electricUvTile);
}

/** Reads a prefab file. */
void Prefab::Init(Pak::File* file, float startX, bool useAlternative, bool async, bool backup) {
    alternative = useAlternative;
    keepBackup = backup;
    unknown8c = 0;
    meshCount = 0;
    x = 1000000000.0f;
    file->Read(&header, sizeof(header));
    behaviours = 0;
    props = 0;
    propsBackup = 0;
    electricDisabled = false;
    x = startX;
    if (behaviourCount) {
        u32 size = behaviourCount * sizeof(PrefabPropBehaviourData);
        behaviours = (PrefabPropBehaviourData*)new char[size];
        file->Read(behaviours, size);
    }
    if (activateCount) {
        u32 size = activateCount * sizeof(PrefabPropActivateData);
        activates = (PrefabPropActivateData*)new char[size];
        file->Read(activates, size);
    }
    if (propCount) {
        props = new Prop[propCount];
        for (u32 i = 0; i < propCount; i++) {
            props[i].InitState(file, behaviours, activates, this);
            Prop& prop = props[i];
            if (prop.parent >= 0) {
                Prop& parent = props[prop.parent];
                u32 flags = prop.flags;
                // The file has every prop in place; from here on, children are relative to their parents.
                if (!(flags & PROP_FLAG_OWN_ROTATION)) {
                    prop.rotation = prop.baseRotation;
                    prop.baseRotation -= parent.rotation;
                }
                if (!(flags & PROP_FLAG_OWN_POSITION)) {
                    prop.baseZ -= parent.position.z;
                    FVec2 rotated = Rotate(FVec2(prop.baseX - parent.position.x, prop.baseY - parent.position.y),
                                           -parent.rotation);
                    props[i].baseX = rotated.x / parent.scale;
                    props[i].baseY = rotated.y / parent.scale;
                    props[i].baseZ = props[i].baseZ / parent.scale;
                }
                if (!(flags & PROP_FLAG_OWN_SCALE)) {
                    props[i].scale = props[i].baseScale;
                    props[i].baseScale /= parent.scale;
                }
                if (parent.firstChild != -1)
                    props[i].nextSibling = parent.firstChild;
                parent.firstChild = i;
                if ((flags & PROP_FLAG_BEHAVIOUR) && props[i].behaviour->kind == BEHAVIOUR_ROPE) {
                    parent.flags |= PROP_FLAG_ROPE;
                    FVec3 way = parent.position - props[i].position;
                    props[i].behaviour->parentDistance = sqrtf(way.x * way.x + way.y * way.y + way.z * way.z);
                    if (parent.parent != -1) {
                        Prop& grandparent = props[parent.parent];
                        grandparent.flags |= PROP_FLAG_ROPE;
                        FVec3 way2 = grandparent.position - parent.position;
                        props[i].behaviour->grandparentDistance = sqrtf(way2.x * way2.x + way2.y * way2.y + way2.z * way2.z);
                    }
                }
            }
        }
        for (u32 i = 0; i < propCount; i++)
            props[i].InitGeometry(props, x, alternative, async);
        if (backup == true) {
            propsBackup = new char[propCount * sizeof(Prop)];
            memcpy(propsBackup, props, propCount * sizeof(Prop));
        }
        propOrder = new u16[propCount];
        file->Read(propOrder, propCount * sizeof(u16));
    }
    surfaces = new PrefabSurface[surfaceCount];
    for (int i = 0; i < surfaceCount; i++)
        file->Read(&surfaces[i], sizeof(PrefabSurface));
    meshes = new PrefabMesh[meshCount];
    for (u32 i = 0; i < meshCount; i++)
        meshes[i].Init(file, stepCount, useAlternative, async);
    gooTile = TileManager::g_tileManager.Add("Textures/goo_fx", true);
    electricTile = TileManager::g_tileManager.Add("Textures/electric_fx", true);
    electricUvTile = TileManager::g_tileManager.Add("Textures/electric_uv", true);
}

/** Goes straight up or down from one height to another, and finds the surface that is hit first. -10000 if there is none. */
float Prefab::GetCollisionPosV(float prefabX, float x, float fromY, float toY, int& outSurface, float& outSlope) {
    if (pending)
        return -10000.0f;
    float localX = x - prefabX;
    if (localX < 0.0f || localX > width)
        return -1.0f;
    float inverse = 1.0f / stepWidth;
    outSlope = 0.0f;
    float position = localX * inverse;
    int step = (int)position;
    float part = position - (float)step;
    float nearest = 9999999.0f;
    float hit = -10000.0f;
    int hitSurface = -1;
    for (int i = step; i != -1; i = surfaces[i].above) {
        const PrefabSurface& surface = surfaces[i];
        if (surface.next < 1)
            continue;
        const PrefabSurface& next = surfaces[surface.next];
        float topChange = next.top - surface.top;
        float bottomChange = next.bottom - surface.bottom;
        float top = surface.top + part * topChange;
        float bottom = surface.bottom + part * bottomChange;
        float topSlope = inverse * topChange;
        float bottomSlope = inverse * bottomChange;
        bool fromInside = top <= fromY && bottom >= fromY;
        bool toInside = top <= toY && bottom >= toY;
        if (!fromInside && toInside) {
            int id;
            float slope;
            float y;
            float distance;
            if (fromY < toY) {
                distance = Abs(top - fromY);
                id = surface.topSurface;
                y = top;
                slope = topSlope;
            } else {
                distance = Abs(bottom - fromY);
                id = surface.bottomSurface;
                y = bottom;
                slope = bottomSlope;
            }
            if (distance < nearest) {
                hitSurface = id;
                hit = y;
                outSlope = slope;
                nearest = distance;
            }
        } else if (toInside && fromInside) {
            float topDistance = Abs(top - fromY);
            float bottomDistance = Abs(bottom - fromY);
            int id;
            float slope;
            float y;
            float distance;
            if (topDistance < bottomDistance) {
                distance = topDistance;
                id = surface.topSurface;
                y = top;
                slope = topSlope;
            } else {
                distance = bottomDistance;
                id = surface.bottomSurface;
                y = bottom;
                slope = bottomSlope;
            }
            if (distance < nearest) {
                hitSurface = id;
                hit = y;
                outSlope = slope;
                nearest = distance;
            }
        } else if (top >= fromY && bottom <= toY) {
            float distance = Abs(top - fromY);
            if (distance < nearest) {
                hitSurface = surface.topSurface;
                hit = top;
                outSlope = topSlope;
                nearest = distance;
            }
        } else if (top >= toY && bottom <= fromY) {
            float distance = Abs(bottom - fromY);
            if (distance < nearest) {
                hitSurface = surface.bottomSurface;
                hit = bottom;
                outSlope = bottomSlope;
                nearest = distance;
            }
        }
    }
    outSurface = hitSurface;
    return hit;
}

/** Draws everything that is solid. The electricity and the goo in the tiles move with the same pair of numbers. */
void Prefab::Render(const FVec2& clipMin, const FVec2& clipMax) {
    if (pending)
        return;
    ParamTable* table = Shaders::GetProgram(Shaders::PREFAB_VERTEX_SIMPLE)->paramTable;
    static FVec2 scroll;
    if (!AppMain::GetGame()->paused) {
        scroll.x += 0.01f;
        scroll.y += 0.01f;
    }
    if (scroll.x > 10.0f)
        scroll.x = 0.0f;
    if (scroll.y > 10.0f)
        scroll.y = 0.0f;
    if (!IsLoaded(TileManager::g_tileManager.textures[electricUvTile]))
        return;
    if (!IsLoaded(TileManager::g_tileManager.textures[electricTile]))
        return;
    if (!IsLoaded(TileManager::g_tileManager.textures[gooTile]))
        return;
    table->Set(ParamTable::kTranslateUV, &scroll);
    table->Set(ParamTable::kTex1, TileManager::g_tileManager.textures[electricUvTile]);
    table->Set(ParamTable::kTex2, TileManager::g_tileManager.textures[electricTile]);
    table->Set(ParamTable::kTex3, TileManager::g_tileManager.textures[gooTile]);
    RenderOpaque(clipMin, clipMax);
    int from = (int)((clipMin.x - x) / stepWidth);
    int to = (int)((clipMax.x - x) / stepWidth);
    if (from < 0)
        from = 0;
    if (to > stepCount)
        to = stepCount;
    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(x, 0.0f, 0.0f)), 1.0f);
    for (u32 i = 0; i < meshCount; i++) {
        if (meshes[i].tile == 1 || meshes[i].tile == 43) {
            AppMain::SetDefaultLights();
        } else {
            table->Set(ParamTable::kLightCol, &diffuse);
            table->Set(ParamTable::kAmbientCol, &ambient);
        }
        meshes[i].Render(from, to, !electricDisabled);
    }
    AppMain::SetDefaultLights();
}

/** Models of the pickups, by upgrade level. */
static const int g_gliderProps[6] = {329, 474, 475, 476, 477, 478};
static const int g_jetpackProps[6] = {5, 468, 469, 470, 471, 472};
static const int g_magnetProps[6] = {330, 462, 463, 464, 465, 466};
/** Percent for each of the 16 ordinary sets of stickers. */
static const int g_stickerSetChance[16] = {12, 12, 11, 10, 9, 8, 8, 7, 6, 5, 4, 3, 2, 1, 1, 1};

/** Decides what a place for a pickup, a goody or a bubble really gets, and loads its model. */
void Prop::InitGeometry(Prop* props, float prefabX, bool alternative, bool async) {
    PlayerState* state = AppMain::GetPlayerState();
    if (flags & (PROP_FLAG_MAYBE_GLIDER | PROP_FLAG_MAYBE_MAGNET | PROP_FLAG_MAYBE_JETPACK | 1 << 28)) {
        float probability = AppMain::GetPickupProbBubble(position.x + prefabX);
        bool placed = false;
        if (state->unknown38 == PICKUP_JETPACK && (flags & PROP_FLAG_MAYBE_JETPACK)) {
            type = PROP_JETPACK_PICKUP;
            placed = true;
        } else if (state->unknown38 == PICKUP_MAGNET && (flags & PROP_FLAG_MAYBE_MAGNET)) {
            type = PROP_MAGNET_PICKUP;
            placed = true;
        } else if (state->unknown38 == PICKUP_GLIDER && (flags & PROP_FLAG_MAYBE_GLIDER)) {
            type = PROP_GLIDER_PICKUP;
            placed = true;
        } else if (VeryRandom::GetRange(0.0f, 0.99999f) < probability) {
            int choices[4];
            int count = 0;
            if (flags & PROP_FLAG_MAYBE_GLIDER)
                choices[count++] = PROP_GLIDER_PICKUP;
            if (flags & PROP_FLAG_MAYBE_MAGNET)
                choices[count++] = PROP_MAGNET_PICKUP;
            if (flags & PROP_FLAG_MAYBE_JETPACK)
                choices[count++] = PROP_JETPACK_PICKUP;
            type = choices[VeryRandom::Get() % (u32)count];
            placed = true;
        }
        if (placed) {
            AppMain::SetPickupLastPosX(position.x + prefabX);
        } else {
            visible = false;
            active = false;
            if (parent != -1) {
                props[parent].visible = false;
                props[parent].active = false;
            }
        }
        unknown8b = true;
    }

    if ((flags & (PROP_FLAG_MAYBE_GOODY | 0x20)) == (PROP_FLAG_MAYBE_GOODY | 0x20)) {
        // A sticker that only the boost with the stickers brings out.
        int sticker;
        if (state->HasStickerSet(0)) {
            // ORIGINAL BEHAVIOR: also looks at a sticker 64, which does not exist.
            for (sticker = 1; sticker <= 64; sticker++)
                if (!state->HasSticker(sticker))
                    break;
        } else {
            do
                sticker = VeryRandom::Get() & 3;
            while (state->stickers[0] & (1 << sticker));
        }
        if (sticker < 64) {
            int stickerType = (u16)_GetStickerInfo(sticker, 0)->prop;
            type = -1;
            if (!AppMain::PropExistsInQueue(stickerType, false))
                AppMain::SetInitialStickerPropIndex((u32)((char*)this - (char*)props) / sizeof(Prop));
            type = stickerType;
            isSticker = true;
            StartRipple();
        }
        Hide(props, true);
    } else if (flags & PROP_FLAG_MAYBE_GOODY) {
        float probability = AppMain::GetGoodyProbBubble();
        bool hasFirstSet = state->HasStickerSet(0);
        if (!hasFirstSet)
            probability *= 5.0f;
        if (VeryRandom::GetRange(0.0f, 0.99999f) < probability) {
            Game* game = AppMain::GetGame();
            int roll = VeryRandom::Get() % 1000;
            int heart = game->config.heartProbability;
            if (roll < heart && hasFirstSet) {
                type = PROP_HEART;
                baseScale = 1.0f;
            } else if (roll >= heart && roll < heart + game->config.freeBoostProbability &&
                       !(state->freebieCollected | !hasFirstSet) && !(state->purchases & PURCHASE_FREE_BOOSTS)) {
                if (AppMain::PropExistsInQueue(PROP_FREEBIE, false)) {
                    Hide(props, false);
                } else {
                    type = PROP_FREEBIE;
                    baseScale = 1.0f;
                }
            } else {
                int specialRoll = VeryRandom::Get() % 1000;
                int chances[64];
                if (AppMain::GetGame()) {
                    chances[0] = AppMain::GetGame()->config.specialStickerProbability;
                    chances[1] = AppMain::GetGame()->config.specialSticker2Probability;
                    chances[2] = AppMain::GetGame()->config.specialSticker3Probability;
                    chances[3] = AppMain::GetGame()->config.specialSticker4Probability;
                } else {
                    chances[0] = 200;
                    chances[1] = 125;
                    chances[2] = 75;
                    chances[3] = 50;
                }
                int set;
                int complete = 0;
                bool special = false;
                for (set = 0; set < 4; set++) {
                    if (state->HasSpecialStickerSet(set)) {
                        complete++;
                    } else if (specialRoll < chances[set]) {
                        special = true;
                        break;
                    }
                }
                if (special && complete <= 3 && hasFirstSet) {
                    static int rolls;
                    rolls++;
                    int sticker;
                    bool has;
                    for (int tries = 1; tries <= 20; tries++) {
                        sticker = (VeryRandom::Get() & 3) | set * 4;
                        has = state->HasSpecialSticker(sticker);
                        if (!has)
                            break;
                    }
                    if (has) {
                        type = PROP_BIG_BUBBLE_2;
                        baseScale *= 0.67f;
                        Hide(props, false);
                    } else {
                        int stickerType = (u16)_GetSpecialStickerInfo(sticker, 0)->prop;
                        type = -1;
                        if (AppMain::PropExistsInQueue(stickerType, false) == true)
                            Hide(props, false);
                        type = stickerType;
                        isSticker = true;
                    }
                } else {
                    int percent = VeryRandom::Get() % 100;
                    int sum = 0;
                    int stickerSet = 0;
                    for (int i = 0; i < 16; i++) {
                        sum += g_stickerSetChance[i];
                        if (percent < sum) {
                            stickerSet = i;
                            break;
                        }
                    }
                    int sticker;
                    if (hasFirstSet) {
                        sticker = (VeryRandom::Get() & 3) | stickerSet * 4;
                    } else {
                        do
                            sticker = VeryRandom::Get() & 3;
                        while (state->stickers[0] & (1 << sticker));
                    }
                    if (state->HasSticker(sticker)) {
                        type = PROP_BIG_BUBBLE_2;
                        baseScale *= 0.67f;
                        Hide(props, false);
                    } else {
                        int stickerType = (u16)_GetStickerInfo(sticker, 0)->prop;
                        type = -1;
                        if (AppMain::PropExistsInQueue(stickerType, false) == true)
                            Hide(props, false);
                        type = stickerType;
                        isSticker = true;
                    }
                }
            }
        } else {
            Hide(props, false);
        }
        StartRipple();
    }

    if (type == PROP_BUBBLE) {
        unknownC = 1;
        float probability = AppMain::GetUpgradeProbBubble();
        if (VeryRandom::GetRange(0.0f, 0.99999f) < probability)
            type = PROP_BIG_BUBBLE;
        StartRipple();
    }
    if (type == PROP_BIG_BUBBLE) {
        unknownC = 2;
        StartRipple();
    }
    if (type == PROP_BIG_BUBBLE_2) {
        unknownC = 10;
        StartRipple();
    }
    if (type == 106 || type == 183) {
        float probability = AppMain::GetSpecialActive(6) ? 1.0f : 0.0f;
        if (VeryRandom::GetRange(0.0f, 1.0f) <= probability) {
            flags |= PROP_FLAG_JAMMED;
            type = PROP_JAMMED_MISSILE;
        }
    }
    if (type == 9 && alternative == true)
        type = 461;

    flags |= PROP_FLAG_PICKUP;
    flags -= PROP_FLAG_PICKUP;
    if ((type >= 474 && type <= 478) || type == PROP_GLIDER_PICKUP) {
        flags |= PROP_FLAG_PICKUP;
        type = g_gliderProps[state->upgradeLevel[PICKUP_GLIDER]];
        unknown8b = true;
    }
    if ((type >= 468 && type <= 472) || type == PROP_JETPACK_PICKUP) {
        flags |= PROP_FLAG_PICKUP;
        type = g_jetpackProps[state->upgradeLevel[PICKUP_JETPACK]];
        unknown8b = true;
    }
    if ((type >= 462 && type <= 466) || type == PROP_MAGNET_PICKUP) {
        flags |= PROP_FLAG_PICKUP;
        type = g_magnetProps[state->upgradeLevel[PICKUP_MAGNET]];
        unknown8b = true;
    }
    if (type == PROP_CREDITS_SCOREBOARD)
        AppMain::SetCreditsScoreboard(this);

    // Simpler bubbles for slow devices.
    int modelNumber = (u16)type;
    if (Resource::GetDevice() <= 9) {
        if (modelNumber == PROP_BUBBLE)
            modelNumber = 625;
        if (modelNumber == PROP_BIG_BUBBLE)
            modelNumber = 626;
        if (modelNumber == PROP_BIG_BUBBLE_2)
            modelNumber = 627;
    } else if (!AppMain::GetEnableOffscreenRender() && modelNumber == PROP_BUBBLE) {
        modelNumber = 488;
    }
    if (modelNumber == 461)
        unknown8c = true;
    char path[128];
    sprintf(path, "Models/Props/prop%d/model", modelNumber);
    model = PropManager::g_propManager.Add(path, async);
    unknown82 = 2;
}
