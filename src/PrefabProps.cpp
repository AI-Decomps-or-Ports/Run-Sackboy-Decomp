/* What happens to the props of a prefab during a run. In the original this is a file of its own too: the code that loads
 * prefabs does not get these functions inlined. */
#include "Prefab.h"

#include <math.h>
#include <string.h>

#include "Player.h"
#include "PlayerState.h"
#include "World.h"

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
            if (props[i].sound->playId == props[i].soundId)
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
                if (props[i].sound->playId == props[i].soundId)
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
