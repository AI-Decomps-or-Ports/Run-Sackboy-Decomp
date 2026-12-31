#include "Prefab.h"

#include <GLES2/gl2.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Player.h"
#include "PlayerState.h"
#include "World.h"

Prefab* Prefab::g_pFirstPending;
TileManager TileManager::g_tileManager;
PropManager PropManager::g_propManager;

/** Whether a picture is there; it may still be loading in the background. */
inline bool IsLoaded(const Texture* texture) { return texture->id || texture->depthId; }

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
        if (props[i].type == PROP_FIRST_COSTUME_PICKUP || props[i].type == PROP_FIRST_COSTUME_PICKUP + 1 ||
            props[i].type == PROP_FIRST_COSTUME_PICKUP + 2 || props[i].type == PROP_FIRST_COSTUME_PICKUP + 3 ||
            props[i].type == PROP_LAST_COSTUME_PICKUP)
            props[i].visible = true;
        if (props[i].type == PROP_SPECIAL_PICKUP)
            props[i].visible = true;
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
void Prefab::PopProp(Prop* prop, bool byPlayer, bool withShield) {
    if (pending)
        return;
    prop = GetRoot(prop);
    bool counted = false;
    PopHierarchy(prop, counted, byPlayer, withShield);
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

void Prefab::PopBrain(Prop* prop, bool byPlayer, bool withShield) {
    prop = GetRoot(prop);
    bool counted = false;
    PopBrainHierarchy(prop, counted, byPlayer, withShield);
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

/** Pops a prop and everything that belongs to it, and counts that for the statistics and missions. */
void Prefab::PopHierarchy(Prop* prop, bool& ioCounted, bool byPlayer, bool withShield) {
    if (pending)
        return;
    prop->visible = false;
    CheckIndirectTriggers(prop, false, true);
    if (byPlayer == true) {
        PlayerState* state = AppMain::GetPlayerState();
        if ((u32)state->stats[53] >= 1000 && !(state->flags & FLAG_POPPED_1000_ENEMIES)) {
            state->flags |= FLAG_POPPED_1000_ENEMIES;
            state->dirty = true;
            state->SaveState();
        }
        int dashTicks = AppMain::GetGame()->world->player->data.dashTicks;
        if ((prop->flags & PROP_FLAG_ENEMY) && !ioCounted) {
            ioCounted = true;
            AppMain::GetGame()->AddStat(53, 1);
            AppMain::GetGame()->SetStat(59, -1);
            if (withShield == true)
                AppMain::GetGame()->AddStat(62, 1);
            if (dashTicks >= 1)
                AppMain::GetGame()->AddStat(65, 1);
        }
        if (withShield == true && (prop->type == 106 || prop->type == 183 || prop->type == 401)) {
            PlayerState* shieldState = AppMain::GetPlayerState();
            if (!(shieldState->flags & FLAG_POPPED_WITH_SHIELD)) {
                shieldState->flags |= FLAG_POPPED_WITH_SHIELD;
                shieldState->dirty = true;
                shieldState->SaveState();
            }
        }
        if (prop->type == 106)
            AppMain::GetGame()->AddStat(54, 1);
        if (prop->type == 401)
            AppMain::GetGame()->AddStat(54, 1);
        if (prop->type == 183)
            AppMain::GetGame()->AddStat(54, 1);
        if (prop->type == 437)
            AppMain::GetGame()->AddStat(56, 1);
        if (prop->type == 452)
            AppMain::GetGame()->AddStat(56, 1);
        if (prop->type == 445)
            AppMain::GetGame()->AddStat(56, 1);
        if (prop->type == 441)
            AppMain::GetGame()->AddStat(55, 1);
        if (prop->type == 456)
            AppMain::GetGame()->AddStat(55, 1);
        if (prop->type == 443)
            AppMain::GetGame()->AddStat(55, 1);
        if (dashTicks >= 1) {
            if (prop->type == 106)
                AppMain::GetGame()->AddStat(66, 1);
            if (prop->type == 401)
                AppMain::GetGame()->AddStat(66, 1);
            if (prop->type == 183)
                AppMain::GetGame()->AddStat(66, 1);
            if (prop->type == 437)
                AppMain::GetGame()->AddStat(68, 1);
            if (prop->type == 452)
                AppMain::GetGame()->AddStat(68, 1);
            if (prop->type == 445)
                AppMain::GetGame()->AddStat(68, 1);
            if (prop->type == 441)
                AppMain::GetGame()->AddStat(67, 1);
            if (prop->type == 456)
                AppMain::GetGame()->AddStat(67, 1);
            if (prop->type == 443)
                AppMain::GetGame()->AddStat(67, 1);
        }
        if (withShield == true) {
            if (prop->type == PROP_SPIKES_2)
                AppMain::GetGame()->AddStat(63, 1);
            if (prop->type == PROP_SPIKES)
                AppMain::GetGame()->AddStat(63, 1);
        }
    }
    if (prop->firstChild != -1)
        PopHierarchy(&props[prop->firstChild], ioCounted, byPlayer, withShield);
    if (prop->nextSibling != -1)
        PopHierarchy(&props[prop->nextSibling], ioCounted, byPlayer, withShield);
}

/** The same for an enemy that Sackboy jumped on: leaves the parts that are marked to stay.
 *  ORIGINAL BEHAVIOR: type 443 is not counted for the dash, as it is above. */
void Prefab::PopBrainHierarchy(Prop* prop, bool& ioCounted, bool byPlayer, bool withShield) {
    if (pending)
        return;
    if (prop->firstChild != -1)
        PopBrainHierarchy(&props[prop->firstChild], ioCounted, byPlayer, withShield);
    if (prop->nextSibling != -1)
        PopBrainHierarchy(&props[prop->nextSibling], ioCounted, byPlayer, withShield);
    if (prop->flags & PROP_FLAG_KEEP)
        return;
    prop->visible = false;
    CheckIndirectTriggers(prop, false, true);
    PlayerState* state = AppMain::GetPlayerState();
    if (byPlayer == true) {
        if ((u32)state->stats[53] >= 1000 && !(state->flags & FLAG_POPPED_1000_ENEMIES)) {
            state->flags |= FLAG_POPPED_1000_ENEMIES;
            state->dirty = true;
            state->SaveState();
        }
        int dashTicks = AppMain::GetGame()->world->player->data.dashTicks;
        if ((prop->flags & PROP_FLAG_ENEMY) && !ioCounted) {
            ioCounted = true;
            AppMain::GetGame()->AddStat(53, 1);
            AppMain::GetGame()->SetStat(59, -1);
            if (withShield == true)
                AppMain::GetGame()->AddStat(62, 1);
            if (dashTicks >= 1)
                AppMain::GetGame()->AddStat(65, 1);
        }
        if (withShield == true && (prop->type == 106 || prop->type == 183 || prop->type == 401)) {
            if (!(state->flags & FLAG_POPPED_WITH_SHIELD)) {
                state->flags |= FLAG_POPPED_WITH_SHIELD;
                state->dirty = true;
                state->SaveState();
            }
        }
        if (prop->type == 106)
            AppMain::GetGame()->AddStat(54, 1);
        if (prop->type == 401)
            AppMain::GetGame()->AddStat(54, 1);
        if (prop->type == 183)
            AppMain::GetGame()->AddStat(54, 1);
        if (prop->type == 437)
            AppMain::GetGame()->AddStat(56, 1);
        if (prop->type == 452)
            AppMain::GetGame()->AddStat(56, 1);
        if (prop->type == 445)
            AppMain::GetGame()->AddStat(56, 1);
        if (prop->type == 441)
            AppMain::GetGame()->AddStat(55, 1);
        if (prop->type == 456)
            AppMain::GetGame()->AddStat(55, 1);
        if (prop->type == 443)
            AppMain::GetGame()->AddStat(55, 1);
        if (dashTicks >= 1) {
            if (prop->type == 106)
                AppMain::GetGame()->AddStat(66, 1);
            if (prop->type == 401)
                AppMain::GetGame()->AddStat(66, 1);
            if (prop->type == 183)
                AppMain::GetGame()->AddStat(66, 1);
            if (prop->type == 437)
                AppMain::GetGame()->AddStat(68, 1);
            if (prop->type == 452)
                AppMain::GetGame()->AddStat(68, 1);
            if (prop->type == 445)
                AppMain::GetGame()->AddStat(68, 1);
            if (prop->type == 441)
                AppMain::GetGame()->AddStat(67, 1);
            if (prop->type == 456)
                AppMain::GetGame()->AddStat(67, 1);
        }
        if (withShield == true) {
            if (prop->type == PROP_SPIKES_2)
                AppMain::GetGame()->AddStat(63, 1);
            if (prop->type == PROP_SPIKES)
                AppMain::GetGame()->AddStat(63, 1);
        }
    }
}

/** Explodes everything that could hurt the player. */
void Prefab::HideDangers() {
    if (pending)
        return;
    for (u32 i = 0; i < propCount; i++) {
        if (props[i].type == PROP_SPIKES || props[i].type == PROP_SPIKES_2 || props[i].type == 64 ||
            props[i].type == 106 || props[i].type == 183 || props[i].type == 401 || props[i].type == 437 ||
            props[i].type == 441 || props[i].type == 443 || props[i].type == 445 || props[i].type == 452 ||
            props[i].type == 456) {
            AppMain::GetGame()->world->AddExplode(5, props[i].GetPosWorldSpace(), FVec3(0.0f, 0.0f, 0.0f));
            PopProp(&props[i], false, false);
            if (props[i].sound) {
                if (props[i].sound->playId == props[i].soundId)
                    props[i].sound->Stop();
                props[i].sound = 0;
            }
        }
    }
}

/** Switches a prop on or off. Some come off their parent then. */
void Prefab::ToggleActive(Prop* prop) {
    if (pending)
        return;
    prop->unknown74 = 0.0f;
    prop->active ^= true;
    prop->phase = 0.0f;
    prop->unknown87 = false;
    prop->unknown89 = false;
    prop->unknown68 = 0.0f;
    if (prop->flags & PROP_FLAG_RANDOM_PHASE)
        prop->phase = VeryRandom::GetRange(0.0f, 1.0f);
    CheckIndirectTriggers(prop, true, false);
    if (prop->active && (prop->flags & PROP_FLAG_LOOSENS)) {
        if (prop->parent >= 0) {
            RemoveChild(prop);
            prop->baseX = prop->position.x;
            prop->baseY = prop->position.y;
            prop->baseZ = prop->position.z;
            if (prop->behaviour2 && prop->behaviour2->unknown0 == BEHAVIOUR_JITTER) {
                prop->offset.x += VeryRandom::GetRange(-0.05f, 0.1f);
                prop->offset.y += VeryRandom::GetRange(-0.1f, 0.1f);
            }
        }
    }
}

/** Sackboy touches a prop that can hurt him: it explodes, unless it is unbreakable. */
void Prop::ResolveCollision() {
    u32 propFlags = flags;
    u32 deadly = propFlags & PROP_FLAG_DEADLY;
    Player* player = AppMain::GetPlayer();
    if (!(propFlags & PROP_FLAG_DEADLY_TOUCH)) {
        if (!deadly || player->data.deathTicks > 0 || player->data.unknownE0a || player->data.spawnTime > 0.0f)
            return;
    }
    if (deadly && player->data.shieldTime == 0.0f && type == 106) {
        AppMain::GetPlayerState()->stats[95] = 1;
        AppMain::GetPlayerState()->dirty = true;
    }
    AudioFX::Play((AudioFX::ID)41, 1.0f, 1.0f, false, false);
    World* world = AppMain::GetGame()->world;
    FVec3 explosion(position.x + prefab->x, position.y, position.z - 0.4f);
    world->AddExplode(20, explosion, FVec3(0.0f, 0.0f, 0.0f));
    if (!(propFlags & PROP_FLAG_UNBREAKABLE)) {
        prefab->PopProp(this, true, player->data.shieldTime > 0.0f);
        prefab->CheckIndirectTriggers(this, false, true);
    }
    if (sound) {
        if (sound->playId == soundId)
            sound->Stop();
        sound = 0;
    }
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

/** Where a line goes through the box around a prop: 1 top, 2 bottom, 3 left, 4 right, or 0. */
int Prop::RayTest(const FVec2& from, const FVec2& to, FVec2& outHit) const {
    FVec2 way = from - to;
    float length = sqrtf(way.x * way.x + way.y * way.y);
    FVec2 a = Rotate(FVec2(from.x - position.x, from.y - position.y), -rotation);
    FVec2 b = Rotate(FVec2(to.x - position.x, to.y - position.y), -rotation);
    GenericModel* shape = PropManager::g_propManager.models[model];
    float left = radius * shape->boundsMin.x;
    float bottom = radius * shape->boundsMin.y;
    float right = radius * shape->boundsMax.x;
    float top = radius * shape->boundsMax.y;
    float scale = 1.0f / length;
    if (a.y > top && b.y < top) {
        float x = a.x + (b.x - a.x) * (a.y - top) * scale;
        if (x > left && x < right) {
            outHit = Rotate(FVec2(x, top), rotation) + FVec2(position.x, position.y);
            return 1;
        }
    }
    if (a.y < bottom && b.y > bottom) {
        float x = a.x + (b.x - a.x) * (bottom - a.y) * scale;
        if (x > left && x < right) {
            outHit = Rotate(FVec2(x, bottom), rotation) + FVec2(position.x, position.y);
            return 2;
        }
    }
    if (a.x < left && b.x > left) {
        float y = a.y + (b.y - a.y) * (left - a.x) * scale;
        if (y > bottom && y < top) {
            outHit = Rotate(FVec2(left, y), rotation) + FVec2(position.x, position.y);
            return 3;
        }
    }
    if (a.x > right && b.x < right) {
        float y = a.y + (b.y - a.y) * (a.x - right) * scale;
        if (y > bottom && y < top) {
            outHit = Rotate(FVec2(right, y), rotation) + FVec2(position.x, position.y);
            return 4;
        }
    }
    return 0;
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
            Prop::InitGeometry(&props[i], x, alternative, async);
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
    table->Set(ParamTable::kDisplacement, &scroll);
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
