/* What happens to the props of a prefab during a run. In the original this is a file of its own too: the code that loads
 * prefabs does not get these functions inlined. */
#include "Prefab.h"

#include <math.h>
#include <string.h>

#include "Matrix44.h"
#include "Player.h"
#include "PlayerState.h"
#include "Stickers.h"
#include "World.h"

static const float DEGREE = 0.01745328f;

static inline float Clamp(float value, float min, float max) {
    if (value < min)
        value = min;
    if (value > max)
        value = max;
    return value;
}

/** Heights of a small wave that some props move with, and where it is now. */
float g_propRipple[32];
int g_propRippleAt;

/** Which of the 32 steps of the wave a place has. */
int Prop::PosToRippleIndex(float x, float y) {
    /* MATCHING AID (not original code): the original compiler did both products at once by itself; written as
       (int)(y * 2.7f) + (int)(x * 4.0f) ours does them one by one. */
    float32x2_t product = vmul_f32((float32x2_t){y, x}, (float32x2_t){2.7f, 4.0f});
    int32x2_t steps = vcvt_s32_f32(product);
    int step = steps[0] + steps[1];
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
            if (props[i].sound->effect == props[i].soundEffect)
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
        if (props[i].flags & PROP_FLAG_COLLECT) {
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
        bool costume = props[i].type >= PROP_FIRST_COSTUME_PICKUP && props[i].type <= PROP_LAST_COSTUME_PICKUP;
        if (costume || props[i].type == PROP_GLIDER_PICKUP)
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
            if (props[i].sound->effect == props[i].soundEffect)
                props[i].sound->Stop();
            props[i].sound = 0;
        }
    }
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
            Prop* prop = &props[i];
            PopProp(prop, false, false);
            if (props[i].sound) {
                if (props[i].sound->effect == props[i].soundEffect)
                    props[i].sound->Stop();
                props[i].sound = 0;
            }
        }
    }
}

/** After a prop was switched on or off, or was popped: starts what waits for that in its parent and in its children. */
void Prefab::CheckIndirectTriggers(Prop* prop, bool activeChanged, bool visibleChanged) {
    if (pending)
        return;
    bool appears = (prop->flags & PROP_FLAG_APPEARS) != 0;
    bool active = prop->active;
    bool visible = prop->visible;
    if (appears)
        visible &= active;
    if (prop->parent >= 0) {
        Prop* parent = &props[prop->parent];
        if ((parent->flags & PROP_FLAG_ACTIVATE) && parent->activate->onKind) {
            u16 kind = parent->activate->onKind;
            const float* kindDelay = &parent->activate->onDelay;
            if (parent->active) {
                kind = parent->activate->offKind;
                kindDelay = &parent->activate->offDelay;
            }
            bool fire = false;
            float delay = 0.0f;
            if (activeChanged == true) {
                if (kind == TRIGGER_ANY_CHILD_ON && active) {
                    fire = true;
                    delay = *kindDelay;
                    if (parent->flags & PROP_FLAG_APPEARS)
                        CheckSpawnAppearParticle(parent, x);
                }
                if (kind == TRIGGER_ANY_CHILD_OFF && !active) {
                    fire = true;
                    delay = *kindDelay;
                }
                if (kind == TRIGGER_ALL_CHILDREN_ON && active && CheckChildActivateStateAll(parent, true)) {
                    fire = true;
                    delay = *kindDelay;
                }
                if (kind == TRIGGER_ALL_CHILDREN_OFF && !active && CheckChildActivateStateAll(parent, false)) {
                    fire = true;
                    delay = *kindDelay;
                }
                if (appears) {
                    if (kind == TRIGGER_ANY_CHILD_VISIBLE && active) {
                        fire = true;
                        delay = *kindDelay;
                    }
                    if (kind == TRIGGER_ANY_CHILD_POPPED && !active) {
                        fire = true;
                        delay = *kindDelay;
                    }
                    if (kind == TRIGGER_ALL_CHILDREN_VISIBLE && active && CheckChildVisibleStateAll(parent, true)) {
                        fire = true;
                        delay = *kindDelay;
                    }
                    if (kind == TRIGGER_ALL_CHILDREN_POPPED && !active && CheckChildVisibleStateAll(parent, false)) {
                        fire = true;
                        delay = *kindDelay;
                    }
                }
            }
            if (visibleChanged == true) {
                if (kind == TRIGGER_ANY_CHILD_VISIBLE && visible) {
                    fire = true;
                    delay = *kindDelay;
                }
                if (kind == TRIGGER_ANY_CHILD_POPPED && !visible) {
                    fire = true;
                    delay = *kindDelay;
                }
                if (kind == TRIGGER_ALL_CHILDREN_VISIBLE && visible && CheckChildVisibleStateAll(parent, true)) {
                    fire = true;
                    delay = *kindDelay;
                }
                if (kind == TRIGGER_ALL_CHILDREN_POPPED && !visible && CheckChildVisibleStateAll(parent, false)) {
                    fire = true;
                    delay = *kindDelay;
                    CheckSpawnAppearParticle(parent, x);
                }
            }
            if (fire == true) {
                if (delay > 0.0f)
                    parent->unknown74 = delay;
                else
                    ToggleActive(parent);
            }
        }
    }
    Prop* child;
    for (int i = prop->firstChild; i != -1; i = child->nextSibling) {
        child = &props[i];
        if (!child->activate || !child->activate->onKind)
            continue;
        PrefabPropActivateData* activate = child->activate;
        u16 kind = activate->onKind;
        const float* kindDelay;
        if (child->active) {
            kindDelay = &activate->offDelay;
            kind = activate->offKind;
        } else {
            kindDelay = &activate->onDelay;
        }
        bool fire = false;
        float delay = 0.0f;
        if (activeChanged == true) {
            if (kind == TRIGGER_PARENT_ON && active) {
                fire = true;
                delay = *kindDelay;
                if (child->flags & PROP_FLAG_APPEARS)
                    CheckSpawnAppearParticle(child, x);
            }
            if (kind == TRIGGER_PARENT_OFF && !active) {
                fire = true;
                delay = *kindDelay;
            }
        }
        if (visibleChanged == true) {
            if (kind == TRIGGER_PARENT_VISIBLE && visible) {
                fire = true;
                delay = *kindDelay;
            }
            if (kind == TRIGGER_PARENT_POPPED && !visible) {
                fire = true;
                delay = *kindDelay;
            }
        }
        if (fire == true) {
            if (delay > 0.0f)
                child->unknown74 = delay;
            else
                ToggleActive(child);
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
            if (prop->behaviour2 && prop->behaviour2->move == MOVE_CHASE) {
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
    if (!(propFlags & PROP_FLAG_COLLECT)) {
        prefab->PopProp(this, true, player->data.shieldTime > 0.0f);
        prefab->CheckIndirectTriggers(this, false, true);
    }
    if (sound) {
        if (sound->effect == soundEffect)
            sound->Stop();
        sound = 0;
    }
}

/** A function, so that the compiler reads both before it decides. */
static inline bool Either(bool a, bool b) { return a || b; }

/** Stops the sound that a prop makes, unless the player for it already plays something else. */
static inline void StopPropSound(Prop* prop) {
    if (prop->sound) {
        if (prop->sound->effect == prop->soundEffect)
            prop->sound->Stop();
        prop->sound = 0;
    }
}

static inline FVec2 Direction(const FVec2& vector) {
    float length = sqrtf(vector.x * vector.x + vector.y * vector.y);
    return FVec2(vector.x / length, vector.y / length);
}

/** Starts the sound of an enemy, without volume at first. */
static inline void StartPropSound(Prop* prop, int sound) {
    prop->sound = AudioFX::Play((AudioFX::ID)sound, 1.0f, 0.0f, true, false);
    if (prop->sound)
        prop->soundEffect = prop->sound->effect;
}

/** Moves the props and starts what Sackboy sets off, and finds out which of them he touches.
 *  playerX and playerY are the middle of Sackboy, halfWidth and halfHeight his size. */
void Prefab::UpdateProps(float deltaTime, const FVec2& playerVelocity, float playerX, float playerY, float halfWidth,
                         float halfHeight, u32& outBubbles, u32& outTouched) {
    if (pending)
        return;
    Game* game = AppMain::GetGame();
    // ORIGINAL BEHAVIOR: the reach of the magnet is always that of the highest upgrade level.
    float magnetDistance = game->config.magnetDistMax + 5.0f * game->config.magnetDistPerUpgradeLevel;
    float magnetDistanceSquared = magnetDistance * magnetDistance;
    float magnetAttract = game->config.magnetAttract;
    Player* sackboy = game->world->player;
    bool untouchable = Either(sackboy->data.unknownE0a, sackboy->data.deathTicks > 0);
    float gliderTime = sackboy->data.pickupTime[0];
    float& magnetTime = sackboy->data.pickupTime[1];
    unknown14 += deltaTime;
    pickupSpin += 0.05f;
    outBubbles = 0;
    FVec2 player(playerX - x, playerY);
    for (u32 i = 0; i < propCount; i++) {
        Prop* prop = &props[i];
        bool visible = prop->visible;
        if (!(game->world->unknown2574 >= 1.0f) && !game->paused && visible && !sackboy->data.unknownE0a &&
            !(sackboy->data.deathTicks > 0)) {
            if (prop->type == 437 || prop->type == 452 || prop->type == 445 || prop->type == 441 ||
                prop->type == 456 || prop->type == 443) {
                // Enemies are louder the closer they are.
                FVec2 way = player - FVec2(prop->position.x, prop->position.y);
                float distanceSquared = way.x * way.x + way.y * way.y;
                if (distanceSquared <= 100.0f) {
                    if (!prop->sound) {
                        if (prop->type == 437)
                            StartPropSound(prop, 97);
                        if (prop->type == 452)
                            StartPropSound(prop, 95);
                        if (prop->type == 445)
                            StartPropSound(prop, 96);
                        if (prop->type == 441)
                            StartPropSound(prop, 98);
                        if (prop->type == 456)
                            StartPropSound(prop, 99);
                        if (prop->type == 443)
                            StartPropSound(prop, 100);
                    }
                    if (prop->sound)
                        prop->sound->SetGain((100.0f - distanceSquared) / 100.0f);
                } else {
                    StopPropSound(prop);
                }
            }
        } else {
            StopPropSound(prop);
        }

        if (!prop->visible)
            continue;
        u16 type = prop->type;
        u32 flags = prop->flags;
        FVec3 oldPosition = prop->position;
        float time = unknown14;
        bool there = visible;
        if (flags & PROP_FLAG_APPEARS)
            there = prop->active && visible;
        if ((flags & PROP_FLAG_ONLY_GLIDING) && !(gliderTime > 0.0f))
            continue;
        if (prop->health == 0) {
            prop->visible = false;
            AppMain::GetGame()->world->AddExplode(50, prop->position, FVec3(0.0f, 0.0f, 0.0f));
            PopProp(prop, true, false);
            StopPropSound(prop);
        }
        if (flags & (PROP_FLAG_ACTIVATE | PROP_FLAG_RANDOM_PHASE)) {
            prop->phase += deltaTime;
            time = prop->phase;
        }
        prop->position = FVec3(prop->baseX, prop->baseY, prop->baseZ);
        FVec2 toPlayer = player - FVec2(prop->baseX, prop->baseY);
        prop->rotation = prop->baseRotation;
        Prop* parentProp = 0;
        if (prop->parent != -1)
            parentProp = &props[prop->parent];

        if (flags & PROP_FLAG_BEHAVIOUR) {
            if (prop->unknown74 > 0.0f) {
                float before = prop->unknown74;
                prop->unknown74 -= deltaTime;
                if (prop->type == 106 || prop->type == 401 || prop->type == 183) {
                    if (before > 0.4f && prop->unknown74 < 0.4f) {
                        // A missile is about to start.
                        float height = Abs(toPlayer.y) * 0.1f - 0.2f;
                        AudioFX::Play((AudioFX::ID)68, 1.0f, 1.0f - Clamp(height, 0.0f, 1.0f), false, false);
                        prop->noseGlows = true;
                    }
                }
                if (prop->unknown74 <= 0.0f) {
                    ToggleActive(prop);
                    time = 0.0f;
                }
            }
            PrefabPropBehaviourData* behaviour = prop->CurrentBehaviour();
            if (prop->unknown87) {
                prop->offset.x = 0.0f;
                prop->offset.y = 0.0f;
            } else {
                float distance;
                if (behaviour->move == MOVE_SWING_X) {
                    prop->position.x += sinf((time + behaviour->phase) * behaviour->speed) * behaviour->amplitudeX;
                    prop->offset.x = 0.0f;
                    prop->offset.y = 0.0f;
                } else if (behaviour->move == MOVE_SWING_Y) {
                    prop->position.y += sinf((time + behaviour->phase) * behaviour->speed) * behaviour->amplitudeX;
                    prop->offset.x = 0.0f;
                    prop->offset.y = 0.0f;
                } else if (behaviour->move == MOVE_CIRCLE) {
                    prop->position.x += sinf((time + behaviour->phase) * behaviour->speed) * behaviour->amplitudeX;
                    prop->position.y += cosf((time + behaviour->phase) * behaviour->speed) * behaviour->amplitudeY;
                    prop->offset.x = 0.0f;
                    prop->offset.y = 0.0f;
                } else if (behaviour->move == MOVE_CHASE) {
                    if (prop->phase > 0.3f && !untouchable) {
                        float part = prop->phase * 0.25f;
                        if (part > 1.1f)
                            part = 1.1f;
                        prop->offset.x = toPlayer.x * part;
                        prop->offset.y = toPlayer.y * part;
                    } else {
                        prop->offset.x *= 0.975f;
                        prop->offset.y *= 0.975f;
                    }
                } else if (behaviour->move == MOVE_LINE_X) {
                    prop->offset.x = behaviour->speed + time * behaviour->acceleration * 60.0f;
                    prop->offset.y = 0.0f;
                    if (prop->offset.x < -behaviour->speedMax)
                        prop->offset.x = -behaviour->speedMax;
                    if (prop->offset.x > behaviour->speedMax)
                        prop->offset.x = behaviour->speedMax;
                    distance = behaviour->distance;
                    if (distance <= 0.0f && prop->unknown68 < distance) {
                        prop->offset.x = distance - prop->unknown68;
                        prop->unknown87 = true;
                    }
                    if (distance > 0.0f && prop->unknown68 > distance) {
                        prop->offset.x = distance - prop->unknown68;
                        prop->unknown87 = true;
                    }
                    if (prop->type == 106 || prop->type == 183 || prop->type == 401) {
                        // The jammer makes missiles explode before they get to Sackboy.
                        Game* game = AppMain::GetGame();
                        if ((prop->flags & PROP_FLAG_ELECTRIC) &&
                            prop->position.x + x <= game->config.missileJammedExplodeDist) {
                            PopProp(prop, false, false);
                            AppMain::GetGame()->world->AddExplode(
                                20, FVec3(prop->position.x + x, prop->position.y, prop->position.z - 0.4f),
                                FVec3(0.0f, 0.0f, 0.0f));
                            AudioFX::Play((AudioFX::ID)41, 1.0f, 1.0f, false, false);
                        }
                    }
                    prop->unknown68 += prop->offset.x;
                } else if (behaviour->move == MOVE_LINE_Y) {
                    prop->offset.y = behaviour->speed + time * behaviour->acceleration * 60.0f;
                    prop->offset.x = 0.0f;
                    if (prop->offset.y < -behaviour->speedMax)
                        prop->offset.y = -behaviour->speedMax;
                    if (prop->offset.y > behaviour->speedMax)
                        prop->offset.y = behaviour->speedMax;
                    distance = behaviour->distance;
                    if (distance <= 0.0f && prop->unknown68 < distance) {
                        prop->offset.y = distance - prop->unknown68;
                        prop->unknown87 = true;
                    }
                    if (distance > 0.0f && prop->unknown68 > distance) {
                        prop->offset.y = distance - prop->unknown68;
                        prop->unknown87 = true;
                    }
                    prop->unknown68 += prop->offset.y;
                } else if (behaviour->move == MOVE_KEEP_AHEAD) {
                    // Never lets Sackboy get closer than this, and goes up or down to where he is.
                    prop->offset.x = 0.0f;
                    float ahead = prop->position.x - (player.x + behaviour->speed);
                    float push = 0.0f;
                    if (ahead < 0.0f) {
                        push = -ahead;
                        float height = player.y - prop->position.y;
                        if (height > 0.0f)
                            prop->offset.y += behaviour->amplitudeX;
                        if (height < 0.0f)
                            prop->offset.y -= behaviour->amplitudeX;
                        if (prop->offset.y > behaviour->amplitudeX)
                            prop->offset.y = behaviour->amplitudeX;
                        if (prop->offset.y < -behaviour->amplitudeX)
                            prop->offset.y = -behaviour->amplitudeX;
                    } else {
                        prop->offset.y = 0.0f;
                    }
                    prop->position.x += push;
                    prop->baseX += push;
                }
            }
            prop->baseX += prop->offset.x;
            prop->baseY += prop->offset.y;
            prop->position.x += prop->offset.x;
            prop->position.y += prop->offset.y;

            if (!prop->unknown89) {
                if (behaviour->kind == BEHAVIOUR_SWAY) {
                    prop->rotation += sinf((time + behaviour->swayPhase) * behaviour->turnSpeed) * behaviour->swayAngle;
                } else if (behaviour->kind == BEHAVIOUR_SPIN) {
                    prop->rotation += time * behaviour->turnSpeed + behaviour->swayPhase;
                } else if (behaviour->kind == BEHAVIOUR_BOUNCE_PAD) {
                    if (prop->swell > 1.0f) {
                        prop->swell -= 0.01f;
                        if (prop->swell < 1.0f)
                            prop->swell = 1.0f;
                    }
                } else if (behaviour->kind == BEHAVIOUR_TURN_TO_ANGLE) {
                    float target = behaviour->bounceAngle * -DEGREE;
                    float step = behaviour->turnSpeed * DEGREE;
                    float left = target - prop->rotation;
                    // ORIGINAL BEHAVIOR: half a turn, where a whole one would be right.
                    if (left < -180.0f * DEGREE)
                        left += 180.0f * DEGREE;
                    if (left > 180.0f * DEGREE)
                        left -= 180.0f * DEGREE;
                    if (left > 0.0f) {
                        left -= step;
                        prop->rotation += step;
                        if (left < 0.0f) {
                            prop->rotation = target;
                            prop->unknown89 = true;
                        }
                    } else if (left < 0.0f) {
                        left += step;
                        prop->rotation -= step;
                        if (left > 0.0f) {
                            prop->rotation = target;
                            prop->unknown89 = true;
                        }
                    }
                    prop->baseRotation = prop->rotation;
                } else if (behaviour->kind == BEHAVIOUR_ROPE && parentProp) {
                    // Like an arm: puts the parent (the elbow) where both parts keep their length.
                    Prop* shoulder = &props[parentProp->parent];
                    float lower = behaviour->parentDistance;
                    float upper = behaviour->grandparentDistance;
                    FVec3 way = prop->position - shoulder->position;
                    float length = sqrtf(way.x * way.x + way.y * way.y + way.z * way.z);
                    FVec3 direction = way / length;
                    float half = (upper + (lower + length)) * 0.5f;
                    float areaSquared = (half - upper) * ((half - lower) * (half * (half - length)));
                    float bend = 0.0f;
                    if (areaSquared > 0.0001f)
                        bend = 2.0f * sqrtf(areaSquared) / length;
                    float along = sqrtf(upper * upper - bend * bend);
                    FVec3 side = Cross(direction, FVec3(0.0f, 1.0f, 0.0f));
                    side /= sqrtf(side.x * side.x + side.y * side.y + side.z * side.z);
                    FVec3 out = Cross(direction, side);
                    out /= sqrtf(out.x * out.x + out.y * out.y + out.z * out.z);
                    parentProp->position = shoulder->position + direction * along - out * bend;
                }
            }
        }

        if ((prop->unknown87 || prop->unknown89) && (prop->flags & PROP_FLAG_LETS_GO))
            sackboy->Unsticky(prop);

        if (parentProp) {
            if (!(flags & PROP_FLAG_OWN_SCALE)) {
                prop->scale = prop->baseScale * parentProp->scale;
                prop->radius = prop->scale * prop->unknown18 * 0.05f;
            }
            if (!(flags & PROP_FLAG_OWN_ROTATION))
                prop->rotation += parentProp->rotation;
            if (!(flags & PROP_FLAG_OWN_POSITION)) {
                prop->position *= parentProp->scale;
                FVec2 turned = Rotate(FVec2(prop->position.x, prop->position.y), parentProp->rotation);
                prop->position.x = parentProp->position.x + turned.x;
                prop->position.y = turned.y + parentProp->position.y;
                prop->position.z += parentProp->position.z;
                toPlayer = player - FVec2(prop->position.x, prop->position.y);
            }
        }

        if (flags & PROP_FLAG_ROLLS) {
            GenericModel* model = PropManager::g_propManager.models[prop->model];
            float size = prop->scale * ((model->boundsMax.x - model->boundsMin.x) * 0.5f) * 0.05f;
            int surface;
            float slope = 0.0f;
            float ground = GetCollisionPosV(x, x + prop->position.x, prop->position.y + 0.2f,
                                            prop->position.y - (size + 0.5f), surface, slope);
            prop->rotation = prop->baseRotation - (2.0f * prop->position.x * 3.14159f) / (2.0f * size * 3.14159f);
            float lowest = prop->position.y - size;
            if (lowest < size)
                lowest = size;
            if (ground >= 0.0f)
                prop->position.y = size + ground;
            else
                prop->position.y -= 0.5f;
            if (prop->position.y < lowest)
                prop->position.y = lowest;
        }

        if (flags & PROP_FLAG_BEHAVIOUR) {
            PrefabPropBehaviourData* behaviour = prop->CurrentBehaviour();
            bool faces = false;
            FVec2 direction;
            if (behaviour->kind == BEHAVIOUR_FACE_PLAYER) {
                direction = Direction(toPlayer);
                faces = true;
            } else if (behaviour->kind == BEHAVIOUR_FACE_PARENT && parentProp) {
                direction = Direction(FVec2(parentProp->position.x, parentProp->position.y) -
                                      FVec2(prop->position.x, prop->position.y));
                faces = true;
            }
            if (faces) {
                float current = prop->rotation;
                float offset = behaviour->bounceAngle;
                float target = atan2f(-direction.x, direction.y);
                current += offset * DEGREE;
                float turn = target - current;
                float otherTurn = target - (current - 360.0f * DEGREE);
                if (Abs(otherTurn) < Abs(turn))
                    turn = otherTurn;
                if (turn < 0.0f) {
                    if (behaviour->turnSpeed * DEGREE < -turn)
                        turn = behaviour->turnSpeed * -DEGREE;
                    prop->rotation += turn;
                }
                if (turn > 0.0f) {
                    if (behaviour->turnSpeed * DEGREE < turn)
                        turn = behaviour->turnSpeed * DEGREE;
                    prop->rotation += turn;
                }
                prop->baseRotation = prop->rotation;
            }
            if (!prop->unknown87 && behaviour->move == MOVE_ABOVE_GROUND) {
                // ORIGINAL BEHAVIOR: looks for the ground without adding the place of the prefab, as it is done above.
                float height = behaviour->speed;
                int surface;
                float slope = 0.0f;
                float ground = GetCollisionPosV(x, prop->position.x, height + prop->position.y,
                                                prop->position.y - behaviour->phase, surface, slope);
                if (ground >= 0.0f) {
                    prop->position.y = height + ground;
                } else {
                    if (prop->position.y < height)
                        prop->position.y = height;
                }
                toPlayer = player - FVec2(prop->position.x, prop->position.y);
            }
        }

        if ((flags & PROP_FLAG_ACTIVATE) && prop->unknown74 <= 0.0f) {
            PrefabPropActivateData* activate = prop->activate;
            int kind = activate->onKind;
            const float* values = &activate->onDelay;
            if (prop->active) {
                kind = activate->offKind;
                values = &activate->offDelay;
            }
            bool fire = false;
            switch (kind) {
            case TRIGGER_PLAYER_NEAR:
                if (toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y < values[0] * values[0]) {
                    fire = true;
                    values++;
                }
                break;
            case TRIGGER_PLAYER_FAR:
                if (toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y > values[0] * values[0]) {
                    fire = true;
                    values++;
                }
                break;
            case TRIGGER_PLAYER_WITHIN_X:
                if (values[0] > -toPlayer.x) {
                    fire = true;
                    values++;
                }
                break;
            case TRIGGER_PLAYER_BEYOND_X:
                if (values[0] < -toPlayer.x) {
                    fire = true;
                    values++;
                }
                break;
            case TRIGGER_MOVE_DONE:
                fire = prop->unknown87;
                break;
            case TRIGGER_TURN_DONE:
                fire = prop->unknown89;
                break;
            }
            if (fire) {
                if (values[0] > 0.0f) {
                    prop->unknown74 = values[0];
                } else {
                    if (prop->type == 187)
                        AudioFX::Play((AudioFX::ID)119, 1.0f, 1.0f, false, false);
                    ToggleActive(prop);
                }
            }
        }

        if (there == true) {
            if (prop->active && (prop->type == 106 || prop->type == 183 || prop->type == 401) &&
                !AppMain::GetPaused()) {
                // The trail of a missile.
                AppMain::GetParticleSystem()->Add(
                    13, FVec3(prop->position.x + x + 1.0f, prop->position.y, prop->position.z), FVec3(5.0f, 0.0f, 0.0f),
                    2);
                AppMain::GetParticleSystem()->Add(
                    12, FVec3(prop->position.x + x + 1.0f, prop->position.y, prop->position.z), FVec3(4.0f, 0.0f, 0.0f),
                    2);
            }
            if (!untouchable && !(flags & PROP_FLAG_SOLID) && (flags & (PROP_FLAG_DEADLY | PROP_FLAG_COLLECT))) {
                if ((flags & PROP_FLAG_COLLECT) && prop->ripples) {
                    float worldX = prop->position.x + x;
                    if (worldX > game->config.guideArrowMinDist && worldX < game->config.guideArrowMaxDist) {
                        Player* sackboy = AppMain::GetPlayer();
                        sackboy->data.bubbleHeightSum += prop->position.y;
                        sackboy->data.bubbleHeightCount++;
                    }
                    if (magnetTime > 0.0f) {
                        float distanceSquared = toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y;
                        if (distanceSquared < magnetDistanceSquared) {
                            float distance = sqrtf(distanceSquared);
                            if (prop->parent != -1 && !(prop->flags & PROP_FLAG_OWN_POSITION)) {
                                prop->flags |= PROP_FLAG_OWN_POSITION;
                                prop->baseX = prop->position.x;
                                prop->baseY = prop->position.y;
                                prop->baseZ = prop->position.z;
                            }
                            FVec2 pull(magnetAttract * (toPlayer.x / distance),
                                       magnetAttract * (toPlayer.y / distance));
                            prop->baseX += pull.x;
                            prop->baseY += pull.y;
                            prop->position.x += pull.x;
                            prop->position.y += pull.y;
                            sackboy->data.unknownE0f = true;
                        }
                    }
                }

                GenericModel* model;
                if (!((prop->flags & PROP_FLAG_LOOSENS) && prop->phase < 0.3f) &&
                    (model = PropManager::g_propManager.models[prop->model],
                     prop->position.x + model->boundsMin.x * prop->radius < player.x + halfWidth) &&
                    prop->position.x + prop->radius * model->boundsMax.x > player.x - halfWidth &&
                    prop->position.y + prop->radius * model->boundsMin.y < playerY + halfHeight &&
                    prop->position.y + prop->radius * model->boundsMax.y > playerY - halfHeight) {
                    if (flags & PROP_FLAG_COLLECT) {
                        prop->visible = false;
                        for (int child = prop->firstChild; child >= 0; child = props[child].nextSibling) {
                            if (props[child].unknownC == 0) {
                                props[child].visible = false;
                                props[child].active = false;
                            }
                        }
                        if (prop->flags & PROP_FLAG_ENEMY) {
                            PopBrain(prop, true, AppMain::GetGame()->world->player->data.shieldTime > 0.0f);
                            AppMain::GetGame()->world->player->BounceBrain();
                            AudioFX::Play((AudioFX::ID)39, 1.0f, 1.0f, false, false);
                        } else if (prop->flags & PROP_FLAG_DEADLY) {
                            PopProp(prop, true, AppMain::GetGame()->world->player->data.shieldTime > 0.0f);
                        }
                        CheckIndirectTriggers(prop, false, true);
                    }
                    if (prop->unknownC) {
                        outBubbles += prop->unknownC;
                        FVec3 smoke(prop->position.x + x, prop->position.y, prop->position.z - 0.4f);
                        FVec3 smokeVelocity(playerVelocity.x * 4.0f, 2.0f, 2.0f);
                        if (prop->unknownC == 1)
                            AppMain::GetGame()->world->AddBubbleSmoke(8, smoke, smokeVelocity);
                        else if (prop->unknownC == 2)
                            AppMain::GetGame()->world->AddBubbleSmokeMedium(8, smoke, smokeVelocity);
                        else if (prop->unknownC == 10)
                            AppMain::GetGame()->world->AddBubbleSmokeLarge(8, smoke, smokeVelocity);
                    }
                    if (flags & PROP_FLAG_TUTORIAL)
                        AppMain::GetGame()->world->TutorialTrigger();
                    prop->ResolveCollision();
                    if (type == PROP_JETPACK_PICKUP) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_JETPACK;
                    } else if (type == PROP_HEART) {
                        outTouched |= TOUCHED_HEART;
                        AppMain::GetParticleSystem()->Add(
                            8, FVec3(x + prop->position.x, prop->position.y + 0.0f, prop->position.z - 0.4f),
                            FVec3(0.0f, 0.0f, 0.0f), 4);
                    } else if (type == PROP_GLIDER_PICKUP) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_GLIDER;
                    } else if (type == PROP_MAGNET_PICKUP) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_MAGNET;
                    } else if (type == PROP_FREEBIE) {
                        outTouched |= TOUCHED_FREEBIE;
                        AppMain::GetParticleSystem()->Add(
                            8, FVec3(x + prop->position.x, prop->position.y + 0.0f, prop->position.z - 0.4f),
                            FVec3(0.0f, 0.0f, 0.0f), 4);
                        AppMain::GetGame()->world->player->CollectFreebie();
                    } else if (type == 462) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_MAGNET;
                    } else if (type == 463) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_MAGNET;
                    } else if (type == 464) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_MAGNET;
                    } else if (type == 465) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_MAGNET;
                    } else if (type == 466) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_MAGNET;
                    } else if (type == 468) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_JETPACK;
                    } else if (type == 469) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_JETPACK;
                    } else if (type == 470) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_JETPACK;
                    } else if (type == 471) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_JETPACK;
                    } else if (type == 472) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_JETPACK;
                    } else if (type == 474) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_GLIDER;
                    } else if (type == 475) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_GLIDER;
                    } else if (type == 476) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_GLIDER;
                    } else if (type == 477) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_GLIDER;
                    } else if (type == 478) {
                        props[i].visible = false;
                        outTouched |= TOUCHED_GLIDER;
                    }
                    for (int sticker = 0; sticker < 64; sticker++) {
                        if (type == _GetStickerInfo(sticker, 0)->prop) {
                            outTouched |= TOUCHED_STICKER;
                            AppMain::GetGame()->world->player->CollectSticker(sticker);
                            AppMain::GetParticleSystem()->Add(
                                8, FVec3(x + prop->position.x, prop->position.y + 0.0f, prop->position.z - 0.4f),
                                FVec3(0.0f, 0.0f, 0.0f), 4);
                        }
                    }
                    for (int sticker = 0; sticker < 16; sticker++) {
                        if (type == _GetSpecialStickerInfo(sticker, 0)->prop) {
                            outTouched |= TOUCHED_SPECIAL_STICKER;
                            AppMain::GetGame()->world->player->CollectSpecialSticker(sticker);
                            AppMain::GetParticleSystem()->Add(
                                8, FVec3(x + prop->position.x, prop->position.y + 0.0f, prop->position.z - 0.4f),
                                FVec3(0.0f, 0.0f, 0.0f), 4);
                        }
                    }
                    if (flags & PROP_FLAG_DEADLY) {
                        if (type == PROP_SPIKES || type == PROP_SPIKES_2)
                            outTouched |= TOUCHED_SPIKES;
                        else if (flags & PROP_FLAG_DEADLY_TOUCH)
                            outTouched |= TOUCHED_EXPLOSIVE;
                        else if (flags & PROP_FLAG_ELECTRIC)
                            outTouched |= TOUCHED_ELECTRIC;
                        else
                            outTouched |= TOUCHED_DEADLY;
                    }
                }
            }
        }

        prop->velocity = prop->position - oldPosition;
        if (prop->position.x < -15.0f && (prop->flags & PROP_FLAG_DEADLY))
            PopProp(prop, false, false);
    }
}

/** A place as seen from something that lies at origin and is turned the other way round by angle. */
static inline FVec2 ToLocal(FVec2 p, FVec2 origin, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    float x = p.x - origin.x;
    float y = p.y - origin.y;
    return FVec2(x * c - y * s, x * s + y * c);
}

/** Where a line goes through the box around a prop: 1 top, 2 bottom, 3 left, 4 right, or 0. */
int Prop::RayTest(const FVec2& from, const FVec2& to, FVec2& outHit) const {
    FVec2 a = ToLocal(from, FVec2(position.x, position.y), -rotation);
    FVec2 b = ToLocal(to, FVec2(position.x, position.y), -rotation);
    GenericModel* shape = PropManager::g_propManager.models[model];
    float left = radius * shape->boundsMin.x;
    float bottom = radius * shape->boundsMin.y;
    float right = radius * shape->boundsMax.x;
    float top = radius * shape->boundsMax.y;
    FVec2 way = from - to;
    float scale = 1.0f / sqrtf(way.x * way.x + way.y * way.y);
    FVec2 along = b - a;
    if (a.y > top && b.y < top) {
        float x = a.x + along.x * ((a.y - top) * scale);
        if (x > left && x < right) {
            outHit = Rotate(FVec2(x, top), rotation) + FVec2(position.x, position.y);
            return 1;
        }
    }
    if (a.y < bottom && b.y > bottom) {
        float x = a.x + along.x * ((bottom - a.y) * scale);
        if (x > left && x < right) {
            outHit = Rotate(FVec2(x, bottom), rotation) + FVec2(position.x, position.y);
            return 2;
        }
    }
    if (a.x < left && b.x > left) {
        float y = a.y + along.y * ((left - a.x) * scale);
        if (y > bottom && y < top) {
            outHit = Rotate(FVec2(left, y), rotation) + FVec2(position.x, position.y);
            return 3;
        }
    }
    if (a.x > right && b.x < right) {
        float y = a.y + along.y * ((a.x - right) * scale);
        if (y > bottom && y < top) {
            outHit = Rotate(FVec2(right, y), rotation) + FVec2(position.x, position.y);
            return 4;
        }
    }
    return 0;
}
