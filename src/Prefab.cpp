#include "Prefab.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Player.h"
#include "PlayerState.h"
#include "World.h"

Prefab* Prefab::g_pFirstPending;
TileManager TileManager::g_tileManager;
PropManager PropManager::g_propManager;

/** Heights of a small wave that some props move with, and where it is now. */
float g_propRipple[32];
int g_propRippleAt;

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
    return texture->IsLoaded() ? texture : 0;
}

Texture* Prefab::GetElectricTextureUV() {
    Texture* texture = TileManager::g_tileManager.textures[electricUvTile];
    return texture->IsLoaded() ? texture : 0;
}

/** Reads a prop from a prefab file. */
void Prop::InitState(Pak::File* file, PrefabPropBehaviourData* behaviours, PrefabPropActivateData* activates, Prefab* owner) {
    memset(this, 0, sizeof(Prop));
    file->Read(this, 40);
    prefab = owner;
    position = FVec3(basePosition.x, basePosition.y, basePosition.z);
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
    alpha = 255;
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

/** Which of the 32 steps of the wave a place has. */
int Prop::PosToRippleIndex(float x, float y) {
    int step = (int)(x * 2.7f) + (int)(y * 2.7f);
    if (step < 0)
        step = -step;
    return step % 32;
}

/** Moves the wave on. */
void Prefab::UpdatePropRipple() {
    int step = g_propRippleAt + 1;
    if (step > 31)
        step = 0;
    g_propRippleAt = step;
    float part = (float)g_propRippleAt * (1.0f / 31.0f);
    for (int i = 0; i < 32; i++) {
        g_propRipple[i] = sinf(part * 3.14159f * 2.0f);
        part += 1.0f / 31.0f;
    }
}

FVec3 Prop::GetPosWorldSpace() { return FVec3(position.x + prefab->x, position.y, position.z); }

/** Puts the props back to where the file has them, apart from those that are gone. */
void Prefab::ResetProps() {
    if (pending)
        return;
    unknown14 = 0.0f;
    for (u32 i = 0; i < propCount; i++) {
        props[i].unknown68 = 0.0f;
        props[i].phase = 0.0f;
        props[i].unknown74 = 0.0f;
        props[i].offset.x = 0.0f;
        props[i].offset.y = 0.0f;
        props[i].offset.z = 0.0f;
        props[i].velocity.x = 0.0f;
        props[i].velocity.z = 0.0f;
        props[i].velocity.y = 0.0f;
        props[i].active = false;
        props[i].unknown87 = false;
        props[i].released = false;
        props[i].unknown89 = false;
        if (props[i].sound) {
            if (props[i].sound->playId == props[i].soundId)
                props[i].sound->Stop();
            props[i].sound = 0;
        }
        if (props[i].flags & PROP_FLAG_RANDOM_PHASE)
            props[i].phase = VeryRandom::GetRange(0.0f, 1.0f);
    }
}

void Prefab::HideAllProps() {
    if (pending)
        return;
    for (u32 i = 0; i < propCount; i++)
        props[i].visible = false;
}

/** For the Double Bubble upgrade: turns every bubble into a big one. */
void Prefab::UpgradeAllBubbles() {
    if (pending)
        return;
    char path[128];
    sprintf(path, "Models/Props/prop%u/model", PROP_BIG_BUBBLE);
    for (u32 i = 0; i < propCount; i++) {
        if (props[i].type == PROP_BUBBLE) {
            props[i].type = PROP_BIG_BUBBLE;
            props[i].unknownC = 2;
            props[i].model = PropManager::g_propManager.Add(path, true);
        }
    }
}

void Prefab::DeleteAllProps() {
    if (pending)
        return;
    if (props) {
        delete[] props;
        props = 0;
    }
    if (behaviours) {
        delete[] behaviours;
        behaviours = 0;
    }
    propCount = 0;
}

/** Takes the props that cannot be broken out of the way of the jetpack, with their children. */
void Prefab::CreateJetpackProps(bool create) {
    if (pending || !create)
        return;
    for (u32 i = 0; i < propCount; i++) {
        if (props[i].flags & PROP_FLAG_UNBREAKABLE) {
            props[i].visible = false;
            for (int child = props[i].firstChild; child >= 0; child = props[child].nextSibling) {
                props[child].visible = false;
                props[child].active = false;
            }
        }
    }
}

/** Shows the costume pickups again, for a player who goes on with a Save-Me Heart. */
void Prefab::ResetPickups() {
    if (pending)
        return;
    for (u32 i = 0; i < propCount; i++) {
        switch (props[i].type) {
            case PROP_FIRST_COSTUME_PICKUP:
            case PROP_FIRST_COSTUME_PICKUP + 1:
            case PROP_FIRST_COSTUME_PICKUP + 2:
            case PROP_FIRST_COSTUME_PICKUP + 3:
            case PROP_LAST_COSTUME_PICKUP:
            case PROP_SPECIAL_PICKUP:
                props[i].visible = true;
                break;
        }
    }
}

/** ORIGINAL BEHAVIOR: never looks at the first prop. */
void Prefab::HideTutorialTriggers() {
    if (pending)
        return;
    for (u32 i = propCount - 1; i > 0; i--) {
        if (props[i].flags & PROP_FLAG_TUTORIAL)
            props[i].visible = false;
        if (props[i].type == PROP_TUTORIAL_TRIGGER) {
            props[i].visible = false;
            if (props[i].parent != -1)
                props[props[i].parent].visible = false;
        }
    }
}

/** Pops a prop together with everything it belongs to. */
void Prefab::PopProp(Prop* prop, bool a, bool b) {
    if (pending)
        return;
    prop = GetRoot(prop);
    bool popped = false;
    PopHierarchy(prop, popped, a, b);
}

/** Whether all children of a prop are (not) active. */
bool Prefab::CheckChildActivateStateAll(Prop* prop, bool active) {
    for (int i = prop->firstChild; i != -1; i = props[i].nextSibling)
        if (props[i].active != active)
            return false;
    return true;
}

bool Prefab::CheckChildVisibleStateAll(Prop* prop, bool visible) {
    for (int i = prop->firstChild; i != -1; i = props[i].nextSibling) {
        bool isVisible = props[i].visible;
        if (props[i].flags & 0x800)
            isVisible &= props[i].active;
        if (isVisible != visible)
            return false;
    }
    return true;
}

void Prefab::CheckSpawnAppearParticle(Prop* prop, float x) {
    if (prop->type == PROP_BIG_BUBBLE || prop->type == PROP_BIG_BUBBLE_2 || prop->type == PROP_BUBBLE) {
        FVec3 position = prop->position;
        position.x += x;
        AppMain::GetParticleSystem()->Add(5, position, FVec3(0.0f, 0.0f, 0.0f), 1);
        AudioFX::Play((AudioFX::ID)40, 1.0f, 1.0f, false, false);
    }
}

void Prefab::PopBrain(Prop* prop, bool a, bool b) {
    prop = GetRoot(prop);
    bool popped = false;
    PopBrainHierarchy(prop, popped, a, b);
}

void Prefab::StopAudio() {
    if (pending)
        return;
    for (u32 i = 0; i < propCount; i++) {
        if (props[i].sound) {
            if (props[i].sound->playId == props[i].soundId)
                props[i].sound->Stop();
            props[i].sound = 0;
        }
    }
}

/** Height of a wall between two places, looking for a surface that y is inside of. */
float Prefab::GetCollisionPosH(float prefabX, float fromX, float toX, float y, int& outSurface) {
    if (pending)
        return 0.0f;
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
