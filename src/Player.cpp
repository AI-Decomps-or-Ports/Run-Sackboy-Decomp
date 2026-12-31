#include "Player.h"
#include "GameConfig.h"
#include "Hud.h"

#include <GLES2/gl2.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Analytics.h"
#include "AppMain.h"
#include "Engine.h"
#include "GameConfig.h"
#include "Hud.h"
#include "PlayerState.h"
#include "Prefab.h"
#include "PrimitiveBuffer.h"
#include "Ribbon.h"
#include "Stickers.h"
#include "World.h"

/** The colours of the menu. The original has them in a header that this file uses too: every file gets its own copy, and
 *  the inline functions of the menu read them. Nothing in this file does.
 *  MATCHING AID (not original code): `volatile` keeps the compiler from dropping them, as those functions did in the
 *  original. Without them the other static variables lie elsewhere. */
static inline u32 MakeColour(u32 red, u32 green, u32 blue) { return red | green << 8 | blue << 16 | 0xff000000; }
static volatile u32 menuColour0 = MakeColour(0x33, 0xa6, 0xfd);
static volatile u32 menuColour1 = MakeColour(0xff, 0x76, 0xff);
static volatile u32 menuColour2 = MakeColour(0xe2, 0x00, 0xd0);
static volatile u32 menuColour3 = MakeColour(0x1e, 0x32, 0x57);
static volatile u32 menuColour4 = MakeColour(0xff, 0x76, 0xff);
static volatile u32 menuColour5 = MakeColour(0x17, 0x2e, 0x57);
static volatile u32 menuColour6 = MakeColour(0x03, 0xdc, 0x56);
static volatile u32 menuColour7 = MakeColour(0x55, 0xb9, 0x49);
static volatile u32 menuColour8 = MakeColour(0xa6, 0xb3, 0x49);
static volatile u32 menuColour9 = MakeColour(0xf7, 0xb0, 0x48);
static volatile u32 menuColour10 = MakeColour(0x60, 0x8c, 0xf5);
static volatile u32 menuColour11 = MakeColour(0x23, 0x3b, 0x66);
static volatile u32 menuColour12 = MakeColour(0xff, 0x76, 0xff);
static volatile u32 menuColour13 = MakeColour(0x33, 0xa6, 0xfd);
static volatile u32 menuColour14 = MakeColour(0x33, 0xa6, 0xfd);
static volatile u32 menuColour15 = MakeColour(0x25, 0x3d, 0x69);
static volatile u32 menuColour16 = MakeColour(0xff, 0x76, 0xff);
static volatile u32 menuColour17 = MakeColour(0xdf, 0x1d, 0x31);
static volatile u32 menuColour18 = MakeColour(0x00, 0xe2, 0xb7);
static volatile u32 menuColours[13] = {
    MakeColour(0xe9, 0x1c, 0xb6), MakeColour(0xec, 0x8c, 0xba), MakeColour(0xe8, 0xbe, 0x18),
    MakeColour(0x65, 0x91, 0xc6), MakeColour(0x7f, 0x7f, 0x7f), MakeColour(0xfb, 0x13, 0x59),
    MakeColour(0x6a, 0xa1, 0x39), MakeColour(0x6a, 0xa1, 0x39), MakeColour(0x0b, 0xc6, 0xc7),
    MakeColour(0x9f, 0x21, 0xce), MakeColour(0xec, 0x8c, 0xba), MakeColour(0xd0, 0x1a, 0x0d),
    MakeColour(0xd0, 0xd0, 0xd0)};

CostumeData Player::m_costumeData[COSTUME_PART_COUNT];
CostumeData Player::m_costumeDataAsync[COSTUME_PART_COUNT];
GenericModel* Player::m_pModelPickup[4];
int Player::m_tetherTransformIndexRight = -1;
int Player::m_tetherTransformIndexLeft = -1;
int Player::m_gliderTransformIndex = -1;
int Player::m_jetpackTransformIndex = -1;
int Player::Data::m_pickupTransform[4];

/** Stops the loading of a part of the costume. */
void Player::CancelCostumePartAsync(CostumePart part) {
    if (m_costumeDataAsync[part].request != -1)
        AsyncFile::Cancel(m_costumeDataAsync[part].request);
    if (m_costumeDataAsync[part].model) {
        delete m_costumeDataAsync[part].model;
        m_costumeDataAsync[part].model = 0;
    }
    m_costumeDataAsync[part].Set(0, AnimData(), 0, -1, -1);
}

void Player::DeleteCostume() {
    for (int i = 0; i < COSTUME_PART_COUNT; i++) {
        if (m_costumeData[i].model) {
            delete m_costumeData[i].model;
            m_costumeData[i].model = 0;
        }
        m_costumeData[i].Set(0, AnimData(), 0, -1, -1);
    }
}

/** Whether every part of the costume that is being loaded has its animations and its model. */
bool Player::AsyncLoadIsDone() {
    for (int i = 0; i < COSTUME_PART_COUNT; i++) {
        CostumeData& part = m_costumeDataAsync[i];
        if (part.request != -1) {
            if (AsyncFile::IsReady(part.request) != true || part.model->pending)
                return false;
        }
    }
    return true;
}

bool Player::IsCostumeLoadPending() {
    CheckCostumeAsync();
    return (m_costumeDataAsync[0].request & m_costumeDataAsync[1].request & m_costumeDataAsync[2].request) != -1;
}

void Player::SetTargetClip(int clip, bool restart) { anim.SetClip(clip, restart); }

/** The new animation goes on from the same place as the old one, for two that belong together. */
void Player::SetTargetClipSync(int clip, bool restart) {
    u32 ticks = anim.to.ticks;
    anim.SetClip(clip, restart);
    anim.to.ticks = ticks;
}

/** The shield of the auto shield upgrade. */
void Player::CollectShieldWithAutoShield() {
    data.shieldTime = AppMain::GetGame()->config.shieldTimeHeart;
    AudioFX::Play((AudioFX::ID)10, 1.0f, 1.0f, false, false);
    data.autoShieldState = FAIRY_SHIELD_GIVEN;
    AppMain::GetGame()->StartCameraPickupPause();
}

void Player::DumpPickup(CostumePickup pickup) {
    data.pickupCount--;
    FVec2 position = data.position;
    data.world->AddVehicleExplode(50, FVec3(position.x, position.y, 0.0f), FVec3(0.0f, 0.0f, 0.0f));
    data.pickupTime[pickup] = 0.0f;
    AppMain::GetGame()->DumpPickup(pickup, data.pickupCount == 0);
}

/** ORIGINAL BEHAVIOR: counts one pickup too many as lost. */
void Player::DumpAllPickups() {
    data.pickupCount--;
    for (int i = 0; i < 4; i++) {
        if (data.pickupTime[i] > 0.0f) {
            data.pickupTime[i] = 0.0f;
            DumpPickup((CostumePickup)i);
        }
    }
}

void Player::DumpShield() {
    data.shieldTime = 0.0f;
    data.shieldFlash = 0.0f;
}

/** Jumping on the head of an enemy. */
void Player::BounceBrain() {
    if (data.velocity.y < 0.0f)
        data.velocity.y *= -0.75f;
    data.velocity.y += 0.2f;
}

void Player::CollectShield() {
    data.shieldTime = AppMain::GetGame()->config.shieldTime;
    AppMain::GetGame()->AddStat(61, 1);
    AudioFX::Play((AudioFX::ID)10, 1.0f, 1.0f, false, true);
}

void Player::CollectShieldAfterUsingHeart() { data.shieldTime = AppMain::GetGame()->config.shieldTimeHeart; }

void Player::CollectShieldAfterDeadlyTouchWithCostumePickup() { data.shieldTime = AppMain::GetGame()->config.shieldTimePickup; }

/** Lets go of a sticky prop. If it stands on a bounce pad, bounces off that. */
void Player::Unsticky(Prop* prop) {
    if (prop && !prop->released) {
        prop->released = true;
        data.stuck = false;
        data.unknownE26 = false;
        if (data.standingOn && data.standingOn->behaviour && data.standingOn->behaviour->kind == BEHAVIOUR_BOUNCE_PAD)
            BouncePad(data.standingOn);
    }
}

/** A prefab is about to be deleted: forgets the prop in it. */
void Player::UnloadPrefab(Prefab* prefab) {
    if (data.standingOn && data.standingOn->prefab == prefab)
        data.standingOn = 0;
}

/** A new bubble hangs on the string: takes the old one away. */
void Player::CollectFreebie() {
    if (data.tetherTexture) {
        delete data.tetherTexture;
        data.tetherTexture = 0;
    }
    data.tetherPropState = -2;
    data.tetherTexture = 0;
    data.tetherProp = 313;
    data.tetherTime = 0.0f;
    PlayerState* state = AppMain::GetPlayerState();
    state->AddStat(51, 1);
    state->freebieCollected = true;
}

/** Flies in from the left, stays next to Sackboy and leaves once the shield has been used. */
void Player::UpdateAutoShieldFairy(float deltaTime) {
    switch (data.autoShieldState) {
    case FAIRY_COMING:
        if (data.fairyOffset.x < -0.1f)
            data.fairyOffset.x += deltaTime * 2.0f;
        else
            data.autoShieldState = FAIRY_HERE;
        break;
    case FAIRY_SHIELD_GIVEN:
        data.fairyPhase = 0.0f;
        data.autoShieldState = FAIRY_LEAVING;
        break;
    case FAIRY_LEAVING:
        if (data.fairyOffset.x > -3.0f)
            data.fairyOffset.x -= deltaTime * 2.0f;
        else
            AppMain::GetGame()->SetSpecialActive(1, false);
        break;
    }
    data.fairyPhase += deltaTime * 2.0f;
    data.fairyOffset.y = sinf(data.fairyPhase) * 0.2f + 1.25f;
    
    data.fairyPosition = data.position + data.fairyOffset;
}

void Player::CollectPickup(CostumePickup pickup) {
    PlayerState* state = AppMain::GetPlayerState();
    int kind = pickup;
    if (kind < 0)
        kind = VeryRandom::Get() & 3;
    AppMain::GetGame()->AddStat(31, 1);
    AppMain::GetGame()->AddStat(32 + kind, 1);
    AppMain::GetGame()->StartCameraPickupPause();
    if (data.pickupTime[kind] <= 0.0f)
        data.pickupCount++;
    data.pickupTime[kind] = AppMain::GetGame()->config.pickupTime[kind][state->upgradeLevel[kind]];
    data.lastPickup = kind;
    if (state->unknown38 == kind)
        state->unknown38 = -1;
    if (kind == PICKUP_GLIDER) {
        SetTargetClip(20, true);
        SetTargetClip(20, true);
    } else if (kind == PICKUP_MAGNET) {
        SetTargetClip(21, true);
        SetTargetClip(21, true);
    } else if (kind == PICKUP_JETPACK) {
        SetTargetClip(22, true);
        SetTargetClip(22, true);
        data.world->InitJetpack();
        data.jetpackOn = true;
    }
    if (state->upgradeLevel[kind] < 5) {
        state->stats[85]++;
        state->dirty = true;
    }
    AudioFX::Play((AudioFX::ID)10, 1.0f, 1.0f, false, false);
}

/** Comes back after dying. With free it costs no hearts. */
void Player::UseContinue(bool free) {
    data.usedContinue = true;
    data.runTime = 0.0f;
    data.unknownE14 = 0.0f;
    data.unknownE0a = false;
    data.stuck = false;
    data.unknownE26 = false;
    data.gliding = false;
    data.unknownE0e = false;
    data.bounced = false;
    data.jumping = false;
    data.jumpUsed = false;
    data.jumpFinished = false;
    data.inGoo = false;
    data.unknownE3b = false;
    data.dashTicks = 0;
    data.deathTicks = 0;
    data.onGround = true;
    data.pickupCount = 0;
    data.shieldTime = 0.0f;
    for (int i = 0; i < 4; i++)
        data.pickupTime[i] = 0.0f;
    data.touchHeld = false;
    data.caught = false;
    data.electrocuted = false;
    data.exploded = false;
    data.spiked = false;
    data.died = false;
    data.position = FVec2(0.0f, 0.0f);
    data.velocity = FVec2(0.0f, 0.0f);
    data.world->ResetWorldAfterDeath();
    if (!free) {
        PlayerState* state = AppMain::GetPlayerState();
        u32 needed = AppMain::GetHeartsNeededToContinue();
        if (state->hearts >= needed) {
            AppMain::GetGame()->AddStat(40, needed);
            state->hearts -= needed;
            state->SaveState();
        }
    }
    RestartNegativitron();
    if (!AppMain::GetCreditsActive())
        AudioFX::Play((AudioFX::ID)28, 1.0f, 1.0f, false, false);
    data.spawnTime = (float)(m_costumeData[0].anim.clips[35].frameCount + 10) / 30.0f;
    anim.reversed = false;
    SetTargetClip(35, true);
    SetTargetClip(35, true);
    spawnAnim.SetClip(37, true);
    data.world->cameraHeight = data.world->cameraHeightTarget = data.position.y + 1.0f;
}

void Player::BouncePad(Prop* prop) {
    float angle = prop->rotation;
    PrefabPropBehaviourData* pad = prop->CurrentBehaviour();
    bool snap = (prop->flags & 0x20) != 0;
    if (snap && pad)
        angle -= pad->bounceAngle * (3.14159f / 180.0f);
    FVec2 along = Rotate(FVec2(1.0f, 0.0f), prop->rotation);
    FVec2 up = Rotate(FVec2(0.0f, 1.0f), prop->rotation);
    if (snap) {
        data.velocity.x = 0.0f;
        data.velocity.y = 0.0f;
        FVec3 center = prop->GetPosWorldSpace();
        FVec2 target = FVec2(center.x, center.y) + up * sackboy.halfHeight;
        data.position.y = target.y;
        data.world->nudge += target.x - data.position.x;
        up = Rotate(FVec2(0.0f, 1.0f), angle);
    } else {
        data.velocity.x *= Abs(along.x);
        data.velocity.y *= Abs(along.y);
    }
    up = up * pad->bounceSpeed;
    data.velocity.x = up.x + data.velocity.x;
    data.velocity.y = up.y + data.velocity.y;
    data.bounced = true;
    data.gliding = false;
    data.unknownE0e = false;
    data.unknownE09 = false;
    data.dashTicks = 0;
    data.jumpClip = 26;
    if (!(VeryRandom::Get() & 1)) {
        switch (VeryRandom::Get() & 1) {
        case 0:
            data.jumpClip = 28;
            break;
        default:
            data.jumpClip = 29;
            break;
        }
    }
    AudioFX::Play((AudioFX::ID)67, 1.0f, 1.0f, false, false);
    AppMain::GetGame()->AddStat(30, 1);
    AppMain::GetGame()->SetStat(60, -1);
}

/** Reminds the player of the stickers that are missing, after four days. */
static inline void SetupStickerNotification(PlayerState* state) {
    int count = state->stats[50];
    if (count >= 2) {
        if (count < 80)
            Resource::SetupLocalNotification(Resource::NOTIFICATION_STICKERS, 345600, count, true,
                                             GetLoc(112, Resource::GetLocale()), 80);
        else
            Resource::SetupLocalNotification(Resource::NOTIFICATION_STICKERS, 345600, 0, false, "", -1);
    }
}

void Player::CollectSticker(int sticker) {
    if (data.tetherTexture) {
        delete data.tetherTexture;
        data.tetherTexture = 0;
    }
    data.tetherProp = 312;
    data.tetherPropState = sticker;
    data.tetherTime = 0.0f;
    data.tetherTexture = Resource::LoadTexture(_GetStickerInfo(sticker, 0)->picture, false, true);
    PlayerState* state = AppMain::GetPlayerState();
    int word = sticker >> 5;
    state->stickers[word] |= 1 << (sticker - (word << 5));
    state->newSticker = true;
    state->dirty = true;
    state->AddStat(50, 1);
    SetupStickerNotification(state);
    int set = sticker / 4;
    if (state->HasStickerSet(set)) {
        char text[128];
        sprintf(text, GetLoc(314, Resource::GetLocale()), GetLoc(336 + set, Resource::GetLocale()));
        AppMain::AddToolTip(text, -1, (AudioFX::ID)12);
        AppMain::SetAdvertEvent(true);
    }
    state->CheckStickerCounts();
}

/** Loads a part of a costume now, unless it is there already. */
bool Player::LoadCostumePart(CostumePart part, int costume, AnimSet set) {
    if (m_costumeData[part].animSet == set && m_costumeData[part].costume == costume)
        return true;
    m_costumeData[part].animSet = set;
    m_costumeData[part].costume = costume;
    if (m_costumeData[part].model) {
        delete m_costumeData[part].model;
        m_costumeData[part].model = 0;
    }
    const char* folder = "Models/Sackboy/gameplay/costume";
    if (set == ANIM_SET_FRONTEND)
        folder = "Models/Sackboy/frontend/costume";
    static char path[128];
    if (part == COSTUME_HEAD)
        sprintf(path, "%s%d/head/model", folder, costume);
    if (part == COSTUME_BODY)
        sprintf(path, "%s%d/body/model", folder, costume);
    if (part == COSTUME_LEGS)
        sprintf(path, "%s%d/legs/model", folder, costume);
    m_costumeData[part].model =
        Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    LoadAnimClip(m_costumeData[part].anim, path, AsyncFile::PRIORITY_0);
    if (part == COSTUME_BODY)
        FindCostumeTransforms();
    return m_costumeData[part].model != 0;
}

/** Starts loading a part of a costume in the background. CheckCostumeAsync() puts it on when it is there. */
bool Player::LoadCostumePartAsync(CostumePart part, int costume, AnimSet set) {
    if (m_costumeDataAsync[part].animSet == set && m_costumeDataAsync[part].costume == costume)
        return true;
    if (m_costumeDataAsync[part].request != -1)
        AsyncFile::Cancel(m_costumeDataAsync[part].request);
    if (m_costumeDataAsync[part].model) {
        delete m_costumeDataAsync[part].model;
        m_costumeDataAsync[part].model = 0;
    }
    m_costumeDataAsync[part].Set(0, AnimData(), 0, -1, -1);
    m_costumeDataAsync[part].animSet = set;
    m_costumeDataAsync[part].costume = costume;
    const char* folder = "Models/Sackboy/gameplay/costume";
    if (set == ANIM_SET_FRONTEND)
        folder = "Models/Sackboy/frontend/costume";
    static char path[128];
    if (part == COSTUME_HEAD)
        sprintf(path, "%s%d/head/model", folder, costume);
    if (part == COSTUME_BODY)
        sprintf(path, "%s%d/body/model", folder, costume);
    if (part == COSTUME_LEGS)
        sprintf(path, "%s%d/legs/model", folder, costume);
    m_costumeDataAsync[part].model =
        Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_1);
    m_costumeDataAsync[part].request = LoadAnimClip(m_costumeDataAsync[part].anim, path, AsyncFile::PRIORITY_1);
    return m_costumeDataAsync[part].model != 0;
}

/** ORIGINAL BEHAVIOR: the zapper gets no bone of its own. */
void Player::FindCostumeTransforms() {
    AnimData& body = m_costumeData[COSTUME_BODY].anim;
    m_tetherTransformIndexRight = body.FindBone(StringCrc32("trSkel_body_right"));
    m_tetherTransformIndexLeft = body.FindBone(StringCrc32("trSkel_body_left"));
    m_gliderTransformIndex = body.FindBone(StringCrc32("trSkel_body_glide"));
    m_jetpackTransformIndex = body.FindBone(StringCrc32("trSkel_body_jet"));
    Data::m_pickupTransform[PICKUP_GLIDER] = m_gliderTransformIndex;
    Data::m_pickupTransform[PICKUP_JETPACK] = m_jetpackTransformIndex;
    Data::m_pickupTransform[PICKUP_MAGNET] = m_tetherTransformIndexRight;
}

/** All the animations go on by a step. */
void Player::AdvanceAnimation(float deltaTime) {
    anim.Advance(m_costumeData[COSTUME_BODY].anim, deltaTime);
    negativitronAnim.Advance(data.negativitronData, deltaTime);
    if (data.usedContinue) {
        spawnAnim.reversed = false;
        spawnAnim.Advance(data.spawnData, deltaTime);
    }
    if (data.leaving && data.runTime <= 3.0f) {
        spawnAnim.reversed = true;
        spawnAnim.Advance(data.spawnData, deltaTime);
    }
    if (data.tether)
        data.tether->Update(data.velocity.x);
}

/** Puts on the costume that is chosen in the save game. */
void Player::RefreshCostume(bool async) {
    int handler = AppMain::GetUpdateHandler();
    AnimSet set = handler != 1 ? ANIM_SET_FRONTEND : ANIM_SET_GAMEPLAY;
    PlayerState* state = AppMain::GetPlayerState();
    if (handler != 1) {
        if (async == true) {
            LoadCostumePartAsync(COSTUME_HEAD, state->costumeWorn[0], set);
            LoadCostumePartAsync(COSTUME_BODY, state->costumeWorn[1], set);
            LoadCostumePartAsync(COSTUME_LEGS, state->costumeWorn[2], set);
            newFaceLayer = GetCostumeGender((Costume)state->costumeWorn[0]) ? FACE_GIRL : FACE_BOY;
            return;
        }
    }
    LoadCostumePart(COSTUME_HEAD, state->costumeWorn[0], set);
    LoadCostumePart(COSTUME_BODY, state->costumeWorn[1], set);
    LoadCostumePart(COSTUME_LEGS, state->costumeWorn[2], set);
    for (int i = 0; i < COSTUME_PART_COUNT; i++) {
        m_costumeData[i].model->SetLayer("boy_eyes", FACE_BOY);
        m_costumeData[i].model->SetLayer("girl_eyes", FACE_GIRL);
    }
    faceLayer = GetCostumeGender((Costume)state->costumeWorn[0]) ? FACE_GIRL : FACE_BOY;
}

/** Puts on a costume that was loaded in the background, once all of it is there. */
void Player::CheckCostumeAsync() {
    if ((m_costumeDataAsync[0].request & m_costumeDataAsync[1].request & m_costumeDataAsync[2].request) == -1)
        return;
    if (!AsyncLoadIsDone())
        return;
    for (int i = 0; i < COSTUME_PART_COUNT; i++) {
        if (m_costumeDataAsync[i].request != -1) {
            if (m_costumeData[i].model) {
                delete m_costumeData[i].model;
                m_costumeData[i].model = 0;
            }
            InitAnimClip(m_costumeDataAsync[i].anim, AsyncFile::GetData(m_costumeDataAsync[i].request));
            AsyncFile::Release(m_costumeDataAsync[i].request);
            m_costumeDataAsync[i].request = -1;
            memcpy(&m_costumeData[i], &m_costumeDataAsync[i], sizeof(CostumeData));
            m_costumeDataAsync[i].Set(0, AnimData(), 0, -1, -1);
            m_costumeData[i].model->SetLayer("boy_eyes", FACE_BOY);
            m_costumeData[i].model->SetLayer("girl_eyes", FACE_GIRL);
            SetTargetClip(66, true);
        }
    }
    faceLayer = newFaceLayer;
    FindCostumeTransforms();
}

/** Something deadly. A costume pickup, the shield or the auto shield saves him; otherwise he dies. */
void Player::DeadlyTouch(DeathType death) {
    if (data.unknownE0a || data.deathTicks > 0 || data.spawnTime > 0.0f)
        return;
    data.world->CleanUpBubbleSequence();
    data.deathType = death;
    PlayerState* state = AppMain::GetPlayerState();
    if (state->runStats[53] != 0) {
        state->stats[89] = 0;
        state->dirty = true;
    } else if (death == DEATH_GENERIC) {
        state->stats[89]++;
        state->dirty = true;
    }
    int i = 0;
    bool saved = false;
    if ((AppMain::GetGodModeEnabled() || !(data.shieldTime <= 0.0f)) && data.deathType != DEATH_SUICIDE)
        return;
    for (; i < 4; i++) {
        if (data.pickupTime[i] > 0.0f) {
            if (pickupSound)
                pickupSound->Stop();
            AudioFX::Play((AudioFX::ID)43, 1.0f, 1.0f, false, false);
            AudioFX::Play((AudioFX::ID)41, 1.0f, 1.0f, false, false);
            AppMain::GetGame()->world->DisableDangers();
            AppMain::GetGame()->world->SetElectricDisabled(true);
            DumpPickup((CostumePickup)i);
            data.warmUp = sackboy.warmUpScalar;
            saved = true;
        }
    }
    if (saved)
        return;
    if (AppMain::GetSpecialActive(1) == true) {
        CollectShieldWithAutoShield();
        return;
    }
    if (data.deathTicks != 0 || data.unknownE0a)
        return;
    int ticks = m_costumeData[0].anim.clips[33].frameCount * 4;
    switch (death) {
    case DEATH_SUICIDE:
        AudioFX::Play((AudioFX::ID)61, 1.0f, 1.0f, false, false);
        data.died = true;
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)5, "Exit From Gameplay");
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)6, "Suicide");
        break;
    case DEATH_GENERIC:
        AudioFX::Play((AudioFX::ID)61, 1.0f, 1.0f, false, false);
        data.died = true;
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)5, "Death");
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)6, "Generic");
        break;
    case DEATH_ELECTROCUTED:
        AudioFX::Play((AudioFX::ID)59, 1.0f, 1.0f, false, false);
        AppMain::GetGame()->AddStat(38, 1);
        data.electrocuted = true;
        ticks = m_costumeData[0].anim.clips[30].frameCount * 4;
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)5, "Death");
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)6, "Electrocuted");
        break;
    case DEATH_EXPLOSION:
        AudioFX::Play((AudioFX::ID)60, 1.0f, 1.0f, false, false);
        data.exploded = true;
        ticks = m_costumeData[0].anim.clips[31].frameCount * 4;
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)5, "Death");
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)6, "Explosion");
        break;
    case DEATH_SPIKED:
        AudioFX::Play((AudioFX::ID)61, 1.0f, 1.0f, false, false);
        AppMain::GetGame()->AddStat(39, 1);
        data.spiked = true;
        ticks = m_costumeData[0].anim.clips[33].frameCount * 4;
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)5, "Death");
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)6, "Spiked");
        break;
    case DEATH_NEGATIVITRON:
        AudioFX::Play((AudioFX::ID)61, 1.0f, 1.0f, false, false);
        data.caught = true;
        ticks = m_costumeData[0].anim.clips[34].frameCount * 4;
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)5, "Death");
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)6, "Negativitron");
        break;
    }
    char text[128];
    sprintf(text, "%d", (int)AppMain::GetGame()->world->GetCurrentSlot().x);
    AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)8, text);
    AppMain::GetAnalytics()->SendCustomDimension(
        (AnalyticsTracker)0, (AnalyticsDimensions)7,
        AppMain::GetGame()->world->GetCurrentSlot().name);
    AppMain::GetGame()->AddStat(37, 1);
    data.deathTicks = ticks;
}

/** One of the stickers that are harder to find. */
void Player::CollectSpecialSticker(int sticker) {
    if (data.tetherTexture) {
        delete data.tetherTexture;
        data.tetherTexture = 0;
    }
    data.tetherProp = 312;
    data.tetherPropState = sticker;
    data.tetherTime = 0.0f;
    data.tetherTexture = Resource::LoadTexture(_GetSpecialStickerInfo(sticker, 0)->picture, false, true);
    PlayerState* state = AppMain::GetPlayerState();
    int word = sticker >> 5;
    state->specialStickers[word] |= 1 << (sticker - (word << 5));
    state->newSticker = true;
    state->dirty = true;
    state->AddStat(50, 1);
    state->AddStat(98, 1);
    SetupStickerNotification(state);
    int set = sticker / 4;
    for (int i = 0; i < 4; i++) {
        if (state->GetSpecialStickerSet(set) == 1)
            state->ClearProgress(PROGRESS_GROUP_STARTED);
    }
    AppMain::SetLatestSpecialStickerGroupCollected(set);
    if (state->HasSpecialStickerSet(set)) {
        AppMain::SetLatestSpecialStickerGroupCompleted(set);
        char text[128];
        switch (set) {
        case 0:
            sprintf(text, GetLoc(505, Resource::GetLocale()), GetLoc(503, Resource::GetLocale()));
            break;
        case 1:
            sprintf(text, GetLoc(505, Resource::GetLocale()), GetLoc(563, Resource::GetLocale()));
            break;
        case 2:
            sprintf(text, GetLoc(505, Resource::GetLocale()), GetLoc(686, Resource::GetLocale()));
            break;
        case 3:
            sprintf(text, GetLoc(505, Resource::GetLocale()), GetLoc(687, Resource::GetLocale()));
            break;
        }
        state->ClearProgress(PROGRESS_GROUP_COMPLETED);
        AppMain::AddToolTip(text, -1, (AudioFX::ID)12);
    } else {
        AppMain::AddToolTip(GetLoc(502, Resource::GetLocale()), -1, (AudioFX::ID)45);
        AppMain::SetAdvertEvent(true);
    }
    state->CheckStickerCounts();
}

/** Takes the shield textures, bones, models and sounds together. The menu makes a Sackboy without a world, who gets only
 *  what he needs there. */
Player::Player(World* newWorld) {
    memset(&data, 0, sizeof(data));
    m_costumeDataAsync[0].Set(0, AnimData(), 0, -1, -1);
    m_costumeDataAsync[1].Set(0, AnimData(), 0, -1, -1);
    m_costumeDataAsync[2].Set(0, AnimData(), 0, -1, -1);
    data.position = FVec2(0.0f, 0.0f);
    data.world = newWorld;
    data.unknownE14 = 0.0f;
    data.runTime = AppMain::GetGame()->config.headstartPositionX + 3.0f;
    data.usedContinue = false;
    data.leaving = false;
    sackboy.SerialiseIn("Config/Vehicles/Sackboy.txt");
    jetpack.SerialiseIn("Config/Vehicles/Jetpack.txt");
    GameConfig::ProcessSerialiseObject(&sackboy, CONFIG_KEY_SACKBOY);
    GameConfig::ProcessSerialiseObject(&jetpack, CONFIG_KEY_JETPACK);
    data.speedMax = sackboy.speedMaxX;
    data.warmUp = 1.0f;
    data.unknownE00 = true;
    shieldFxTexture = Resource::LoadTexture("Textures/shield_fx", false, false);
    shieldUvTexture = Resource::LoadTexture("Textures/shield_uv", false, false);
    shieldFxTexture->SetWrapU(true);
    shieldFxTexture->SetWrapV(true);
    shieldUvTexture->SetWrapU(true);
    shieldUvTexture->SetWrapV(true);
    pickupSound = 0;
    data.unknownE10 = false;
    RefreshCostume(false);
    if (newWorld) {
        PlayerState* state = AppMain::GetPlayerState();
        int gliderLevel = state->upgradeLevel[PICKUP_GLIDER];
        int magnetLevel = state->upgradeLevel[PICKUP_MAGNET];
        int jetpackLevel = state->upgradeLevel[PICKUP_JETPACK];
        int shieldLevel = state->upgradeLevel[4];
        char path[256];
        sprintf(path, "Models/Misc/Jetpack_%d/model", jetpackLevel + 1);
        data.pickupModels[PICKUP_JETPACK] = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        sprintf(path, "Models/Misc/Glider_%d/model", gliderLevel + 1);
        data.pickupModels[PICKUP_GLIDER] = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        sprintf(path, "Models/Misc/Magnet_%d/model", magnetLevel + 1);
        data.pickupModels[PICKUP_MAGNET] = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        sprintf(path, "Models/Misc/MagnetRing_%d/model", magnetLevel + 1);
        data.magnetRingModel = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        data.magnetRingLayer2Model = Resource::LoadModel("Models/Misc/MagnetRing_Layer2/model", false, true,
                                                         AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        sprintf(path, "Models/Misc/Shield_%d/model", shieldLevel + 1);
        data.shieldModel = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        data.shieldHighlightModel = Resource::LoadModel("Models/Misc/Shield_Highlight/model", false, true,
                                                        AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        data.stickersModel = Resource::LoadModel("Models/Stickers/gameplay/costume0/body/model", false, true,
                                                 AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        LoadAnimClip(data.bodyData, "Models/Stickers/gameplay/costume0/body/model", AsyncFile::PRIORITY_0);
        data.cameraBone = data.bodyData.FindBone(StringCrc32("trSkel_body_camera"));
        data.aimBone = data.bodyData.FindBone(StringCrc32("trSkel_body_aim"));
        anim40.from.clip = 84;
        anim40.to.clip = 84;
        data.spawnModel = Resource::LoadModel("Models/Spawn/gameplay/costume0/body/model", false, true,
                                              AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
        LoadAnimClip(data.spawnData, "Models/Spawn/gameplay/costume0/body/model", AsyncFile::PRIORITY_0);
        spawnAnim.from.clip = 37;
        spawnAnim.to.clip = 37;
        spawnAnim.reversed = true;
        InitialiseNegativitron();
        data.tether = new Tether(true);
        data.tether->gravity = -0.00001f;
        data.tether->stiffness = 0.1f;
        data.tether->restLength = 0.1f;
        data.tether->damping = 0.98f;
        data.tetherEnd = FVec2(0.0f, 0.0f);
        data.tetherTime = 4.25f;
        data.tetherProp = 311;
        data.tetherPropState = -1;

        data.fairyFlyTextures[0] = Resource::LoadTexture("Textures/fairy/fairy_fly_frame1", false, false);
        data.fairyFlyTextures[1] = Resource::LoadTexture("Textures/fairy/fairy_fly_frame2", false, false);
        data.fairyWandTextures[0] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame1", false, false);
        data.fairyWandTextures[1] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame2_6", false, false);
        data.fairyWandTextures[2] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame3", false, false);
        data.fairyWandTextures[3] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame4", false, false);
        data.fairyWandTextures[4] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame5", false, false);
        data.fairyWandTextures[5] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame2_6", false, false);
        data.fairyWandTextures[6] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame7", false, false);
        data.fairyWandTextures[7] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame8", false, false);
        data.fairyWandTextures[8] = Resource::LoadTexture("Textures/fairy/fairy_wand_frame9", false, false);
        data.starTexture = Resource::LoadTexture("Textures/fairy/star", false, false);
        data.twinkleTexture = Resource::LoadTexture("Textures/fairy/twinkle", false, false);
        data.fairyFrame = 0;
        data.fairyOffset = FVec2(-3.0f, 0.0f);
        data.fairyPhase = 0.0f;
        data.fairyWand = FVec2(-3.0f, 0.0f);
        for (int i = 0; i < 9; i++) {
            data.starPositions[i] = FVec2((float)i * -(2.0f / 9.0f) - 0.25f, VeryRandom::GetRange(-0.15f, 0.15f));
            data.starTimes[i] = 0.0f;
            data.starFlags[i] = false;
            data.starLifetimes[i] = VeryRandom::GetRange(2.0f, 7.0f);
        }
        for (int i = 0; i < 5; i++) {
            data.twinklePositions[i] =
                data.fairyWand + FVec2(VeryRandom::GetRange(-0.4f, 0.1f), VeryRandom::GetRange(-0.1f, 0.4f));
            data.twinkle1104[i] = VeryRandom::GetRange(0.0f, 1.0f);
            data.twinkle1118[i] = VeryRandom::GetRange(0.0f, 1.0f);
            data.twinkle112c[i] = VeryRandom::GetRange(0.0f, 4.0f);
        }

        data.soundDd8 = 0;
        data.soundDdc = 0;
        data.unknownDe0 = 1.0f;
        data.soundDe4 = 0;
        data.soundDe8 = 0;
        data.soundDec = 0;
        sprintf(path, "Textures/contrail%d", gliderLevel + 1);
        data.contrailTexture = Resource::LoadTexture(path, false, false);
        data.ribbons[0] = new Ribbon(32, data.contrailTexture);
        data.ribbons[1] = new Ribbon(32, data.contrailTexture);
    }
    anim.from.clip = ANIM_CLIP_RUN;
    anim.to.clip = ANIM_CLIP_RUN;
    data.pickupCount = 0;
    data.shieldTime = 0.0f;
    data.unknownFbc = 0;
    data.unknownFc0 = 0;
    data.unknownE48 = 0;
    for (int i = 0; i < 4; i++)
        data.pickupTime[i] = 0.0f;
}

template <class T> static inline void SafeDelete(T*& pointer) {
    if (pointer) {
        delete pointer;
        pointer = 0;
    }
}

static inline void SafeStop(AudioSource*& sound) {
    if (sound) {
        sound->Stop();
        sound = 0;
    }
}

Player::~Player() {
    if (data.world) {
        SafeDelete(data.magnetRingModel);
        SafeDelete(data.magnetRingLayer2Model);
        SafeDelete(data.shieldModel);
        SafeDelete(data.shieldHighlightModel);
        SafeDelete(data.negativitronModel);
        SafeDelete(data.spawnModel);
        SafeDelete(data.stickersModel);
        SafeDelete(data.tether);
        SafeDelete(data.tetherTexture);
        for (int i = 0; i < 2; i++)
            SafeDelete(data.fairyFlyTextures[i]);
        for (int i = 0; i < 9; i++)
            SafeDelete(data.fairyWandTextures[i]);
        SafeDelete(data.starTexture);
        SafeDelete(data.twinkleTexture);
        SafeDelete(data.pickupModels[PICKUP_GLIDER]);
        SafeDelete(data.pickupModels[PICKUP_JETPACK]);
        SafeDelete(data.pickupModels[PICKUP_MAGNET]);
        SafeDelete(data.ribbons[0]);
        SafeDelete(data.ribbons[1]);
        SafeDelete(data.contrailTexture);
        SafeStop(data.soundDd8);
        SafeStop(data.soundDdc);
        SafeStop(data.soundDe4);
        SafeStop(data.soundDe8);
        SafeStop(data.soundDec);
        SafeStop(data.negativitronLoop);
    }
    SafeDelete(shieldFxTexture);
    SafeDelete(shieldUvTexture);
    CancelCostumePartAsync(COSTUME_HEAD);
    CancelCostumePartAsync(COSTUME_BODY);
    CancelCostumePartAsync(COSTUME_LEGS);
}

/** Colour of the string. */
static FVec4 tetherColour(100.0f / 255.0f, 187.0f / 255.0f, 254.0f / 255.0f, 1.0f);

/** Moves the ends of the string along with his hands, and shows what hangs on it: a sticker or a bubble, with its name
 *  in a circle around it. */
void Player::UpdateTether(float deltaTime) {
    Matrix44 right = anim.GetCurrentMatrix(m_costumeData[COSTUME_BODY].anim, m_tetherTransformIndexRight);
    Matrix44 left = anim.GetCurrentMatrix(m_costumeData[COSTUME_BODY].anim, m_tetherTransformIndexLeft);
    FVec3 rightHand(right.m[3][0], right.m[3][1], right.m[3][2]);
    FVec3 leftHand(left.m[3][0], left.m[3][1], left.m[3][2]);
    if (anim.to.clip == 36)
        data.unknownE14 = (rightHand.x + leftHand.x) * 0.5f * 0.05f;
    else if (!data.unknownE0a && data.deathTicks <= 0)
        data.unknownE14 = 0.0f;
    rightHand = rightHand * 0.05f;
    leftHand = leftHand * 0.05f;
    AppMain::GetTether()->SetStartPos(rightHand + FVec3(data.position.x, data.position.y, 0.0f), right.GetRow3(2) * 0.25f);
    AppMain::GetTether()->SetHoldPos(leftHand + FVec3(data.position.x, data.position.y, 0.0f), left.GetRow3(2) * 0.25f);
    if (!data.tether || AppMain::GetGame()->postRaceScreenActive)
        return;
    data.tether->SetStartPos(rightHand + FVec3(data.position.x, data.position.y, 0.0f));
    const FVec3& end = data.tether->GetEndPos();
    data.tetherEnd = FVec2(end.x, end.y);
    FVec2 screen;
    AppMain::Project(FVec3(data.tetherEnd.x, data.tetherEnd.y, 0.0f), screen);
    if (!AppMain::GetGame()->paused)
        data.tetherTime += deltaTime;
    float scale;
    float alpha;
    if (data.tetherTime < 0.25f) {
        alpha = data.tetherTime * 4.0f;
        scale = sinf(alpha * 3.14159f * 0.75f) * 1.4142f;
    } else if (data.tetherTime < 3.75f) {
        scale = 1.0f;
        alpha = 1.0f;
    } else {
        alpha = (4.0f - data.tetherTime) * 4.0f;
        if (alpha < 0.0f)
            scale = 0.0f;
        else
            scale = (1.0f - alpha) * 2.0f + 1.0f;
    }
    if (scale > 0.0f) {
        PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        u32 colour = (int)(alpha * 255.0f) << 24 | 0xffffff;
        Hud::AddScaledSprite((Hud::Image)21, buffer, screen.x, screen.y, scale, scale, true, colour);
        if (data.tetherPropState == -1) {
            Hud::AddScaledSprite((Hud::Image)116, buffer, screen.x, screen.y, scale, scale, true, colour);
        } else if (data.tetherPropState == -2) {
            Hud::AddScaledSprite((Hud::Image)253, buffer, screen.x, screen.y, scale, scale, true, colour);
        } else {
            buffer->SetTexture(data.tetherTexture);
            float size = scale * 32.0f;
            buffer->AddQuad(FVec2(screen.x - size, screen.y - size), FVec2(screen.x + size, screen.y - size),
                            FVec2(screen.x + size, screen.y + size), FVec2(screen.x - size, screen.y + size),
                            FVec2(0.0f, 0.0f), FVec2(1.0f, 0.0f), FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), colour, colour,
                            colour, colour);
        }
        buffer->PrintCircle(AppMain::GetTrueTypeFont((AppMain::FontStyle)0), screen,
                            AppMain::GetTrueTypeFontSize((AppMain::FontStyle)1), scale, data.tetherTime * -20.0f - 90.0f,
                            70.0f, false, colour, GetLoc(data.tetherProp, Resource::GetLocale()));
    }
    FVec4 colour = tetherColour;
    colour.w = alpha;
    data.tether->SetRgba(colour);
}

/** Ends what the player does with a jump: Sackboy stands on something again. */
static inline void Land(Player::Data& data) {
    data.jumping = false;
    data.jumpFinished = false;
    data.onGround = true;
    data.unknownE0e = false;
    data.airTicks = 0;
    data.unknownE01 = false;
}

static inline FVec3 Raise(FVec2 position, float z) { return FVec3(position.x, position.y, z); }

/** Whether touching a prop hurts. */
static inline bool IsDeadly(const Prop* prop) {
    return (prop->flags & PROP_FLAG_DEADLY) && (!(prop->flags & PROP_FLAG_APPEARS) || prop->active);
}

static inline bool IsBouncePad(const Prop* prop) {
    return prop->behaviour && prop->behaviour->kind == BEHAVIOUR_BOUNCE_PAD;
}

/** Starts a sound that goes on until it is stopped, unless it plays already. */
static inline void StartLoop(AudioSource*& sound, int id) {
    if (!sound)
        sound = AudioFX::Play((AudioFX::ID)id, 1.0f, 1.0f, true, false);
}

static inline void StopLoop(AudioSource*& sound) {
    if (sound) {
        sound->Stop();
        sound = 0;
    }
}

/** A step of Sackboy's run: what the player does, how he moves, and what he runs into. */
void Player::Update(float deltaTime) {
    Game* game = AppMain::GetGame();
    PlayerState* state = AppMain::GetPlayerState();
    u32 bubbles = 0;
    u32 touched = 0;
    if (game->postRaceScreenActive)
        data.world->StopPropAudio();
    else
        data.world->UpdateProps(deltaTime, data.position.x, data.position.y + sackboy.halfHeight, 0.3f,
                                sackboy.halfHeight, bubbles, touched);

    if (game->introScreenActive) {
        SetTargetClip(4, false);
        data.world->cameraHeightTarget = data.position.y + 1.5f;
        AdvanceAnimation(deltaTime);
        data.starting = false;
        return;
    }

    static bool resultShown = false;
    if (game->postRaceScreenActive) {
        // He stands next to the results, and is glad about them or not.
        data.position.x = 1.0f;
        data.position.y = 0.15f;
        if (!resultShown) {
            resultShown = true;
            u32 best = state->bestStats[STAT_SCORE].i;
            if ((u32)game->score < best) {
                if ((u32)game->score < (u32)((float)best * 0.1f))
                    SetTargetClip(2, false);
                else
                    SetTargetClip(0, false);
            } else {
                SetTargetClip(3, false);
            }
            game->AddStat(70, 1);
            if (state->stats[70] <= 20)
                game->AddStat(17, state->RunStatFloat(0));
        }
        data.world->cameraHeightTarget = data.position.y + 1.5f;
        UpdateNegativitron(deltaTime);
        AdvanceAnimation(deltaTime);
        return;
    }

    data.position.x = 0.0f;
    if (game->gameStart || ((game->specialActive[2] | game->specialActive[3]) && !game->unknown35 && data.runTime < 3.0f)) {
        // The run begins: the camera flies to Sackboy.
        if (AppMain::GetCreditsActive() == true) {
            AppMain::SetGameStart(false);
            data.world->UpdateCamera(1.0f);
            AudioFX::Play((AudioFX::ID)28, 1.0f, 1.0f, false, false);
            AudioBeginMusic("credits", true);
        } else if (!data.starting) {
            SetTargetClip(5, false);
            data.startTicks = (float)(m_costumeData[0].anim.clips[5].frameCount * 4);
            data.starting = true;
            anim40.SetClip(84, false);
            AudioFX::Play((AudioFX::ID)78, 1.0f, 1.0f, false, false);
            AudioBeginMusic("gardens", true);
            AppMain::GetGame()->AddStat(69, 1);
        } else {
            if (data.startTicks > 0.0f)
                data.startTicks -= 1.0f;
            else
                AppMain::SetGameStart(false);
            UpdateNegativitron(deltaTime);
            AdvanceAnimation(deltaTime);
            anim40.Advance(data.bodyData, deltaTime);
            FVec3 camera = anim40.GetCurrentTrans(data.bodyData, data.cameraBone);
            FVec3 focus = anim40.GetCurrentTrans(data.bodyData, data.aimBone);
            data.world->SetGameStartCamera(camera * 0.05f, focus * 0.05f);
            data.velocity.x = 0.0f;
            if (data.deathTicks >= 1) {
                AppMain::SetGameStart(false);
                data.world->UpdateCamera(1.0f);
            }
        }
        if (data.deathTicks >= 1) {
            data.velocity.x = 0.0f;
            data.deathTicks--;
            if (data.deathTicks == 0) {
                data.unknownE0a = true;
                data.velocity.x = 0.0f;
            }
        }
        return;
    }

    if (!data.unknownE0a && data.deathTicks <= 0 && !AppMain::GetGame()->specialActive[1] && data.runTime < 3.0f &&
        !AppMain::GetCreditsActive() && !AppMain::GetTutorialActive() && (state->purchases & PURCHASE_AUTO_SHIELD))
        AppMain::GetGame()->SetSpecialActive(1, true);

    // Cheats for testing.
    if (AppMain::GetMaxSpeed() == true)
        data.speedMax = sackboy.maxIncreasingSpeed;
    if (AppMain::GetHalfSpeed() == true)
        data.speedMax = sackboy.maxIncreasingSpeed * 0.5f;
    if (AppMain::GetBoostUp() == true)
        data.position.y = sackboy.boostY;

    if (AppMain::GetSpecialActive(1) == true)
        UpdateAutoShieldFairy(deltaTime);
    resultShown = false;
    if (data.spawnTime > 0.0f) {
        data.spawnTime -= deltaTime;
        AdvanceAnimation(deltaTime);
        return;
    }
    if (data.unknownE0a) {
        AdvanceAnimation(deltaTime);
        UpdateNegativitron(deltaTime);
        return;
    }
    if (data.world->unknown188)
        return;

    // The shield is drawn weaker in its last second.
    if (data.shieldTime > 1.0f) {
        data.shieldTime -= deltaTime;
        if (data.shieldTime <= 0.0f)
            DumpShield();
        if (data.shieldFlash < 1.0f)
            data.shieldFlash += deltaTime * 3.0f;
        if (data.shieldFlash > 1.0f)
            data.shieldFlash = 1.0f;
    } else if (data.shieldTime != 0.0f) {
        data.shieldTime -= deltaTime;
        if (data.shieldTime <= 0.0f) {
            DumpShield();
        } else {
            if (data.shieldFlash > 0.0f)
                data.shieldFlash -= deltaTime;
            if (data.shieldFlash < 0.0f)
                data.shieldFlash = 0.0f;
        }
    }

    for (int i = 0; i < 4; i++) {
        if (data.pickupTime[i] > 0.0f) {
            float before = data.pickupTime[i];
            data.pickupTime[i] -= deltaTime;
            if (before > 4.0f && data.pickupTime[i] <= 4.0f)
                pickupSound = AudioFX::Play((AudioFX::ID)42, 1.0f, 1.0f, false, false);
            if (data.pickupTime[i] <= 0.0f) {
                data.pickupTime[i] = 0.0f;
                DumpPickup((CostumePickup)i);
                if (i == PICKUP_JETPACK)
                    data.jetpackOn = true;
            }
        }
    }

    if (AppMain::TransitionFinished() == true)
        game->ShowMissionOverlay();

    // What the player does. Holding a finger on the screen jumps, longer for a higher jump, and glides with the
    // glider or flies with the jetpack; a swipe to the right dashes.
    bool thrusted = false;
    if (data.deathTicks == 0) {
        bool wasGliding = data.gliding;
        data.touchHeld = false;
        data.gliding = false;
        data.thrusting = false;
        float width = AppMain::GetLogicalWidth();
        float height = AppMain::GetLogicalHeight();
        if (data.dashTicks >= 1)
            data.dashTicks--;
        if (!data.onGround)
            data.airTicks++;
        bool allowed = true;
        if (data.runTime > 3.0f)
            allowed = !game->unknown38;
        if (!game->gameStart) {
            if (AppMain::GetTutorialActive() == true) {
                data.unknownE00 = false;
                allowed = true;
            }
        }
        if ((game->world->sequence.names.size() != 0 || allowed) && !game->introScreenActive &&
            !(game->postRaceScreenActive || game->creditsActive)) {
            AppMain::DisableIAPChecking();
            if (AppMain::TouchTestRect(FVec2(0.0f, 0.0f), FVec2(width, height), 0, true) == true) {
                if (!data.unknownE00 && data.touchTicks >= 2) {
                    data.unknownE02 = true;
                    FVec2 drag = AppMain::TouchGetDragDelta(true);
                    if (AppMain::GetReversed() == true)
                        drag.x = -drag.x;
                    if (drag.x > 40.0f && !HasPickup(PICKUP_JETPACK) && !data.inGoo &&
                        (AppMain::GetTutorialActive() != true || AppMain::GetTutorialDashAllowed() == true)) {
                        if (data.dashTicks == 0 && !data.bounced && !data.unknownE26) {
                            int level = state->upgradeLevel[6];
                            data.dashTicks =
                                game->config.dashTicks + level * game->config.dashTicksPerLevel;
                            data.velocity.y = 0.0f;
                            data.unknownE01 = true;
                            game->AddStat(64, 1);
                            AudioFX::Play((AudioFX::ID)91, 1.0f, 1.0f, false, false);
                            if (GetNegState() == 4)
                                data.unknownE48 = 0;
                        }
                    } else {
                        data.touchHeld = true;
                        if (HasPickup(PICKUP_JETPACK)) {
                            data.jumping = false;
                            data.jumpUsed = false;
                            data.gliding = false;
                            data.unknownE09 = false;
                            data.onGround = false;
                            data.bounced = false;
                            data.jumpFinished = false;
                            if (data.position.y < jetpack.maxThrustHeight) {
                                data.velocity.y += jetpack.flyThrustAccel;
                                data.world->AddJetpackSmoke(
                                    FVec3(data.position.x - 0.2f, data.position.y + 0.3f, 4.0f),
                                    FVec3(-1.1f, -1.5f, 0.0f));
                                StartLoop(data.soundDdc, 66);
                                if (data.soundDdc) {
                                    data.unknownDe0 += 0.01f;
                                    data.soundDdc->SetPitch(data.unknownDe0);
                                }
                                if (!data.soundDd8) {
                                    AudioFX::Play((AudioFX::ID)63, 1.0f, 1.0f, false, false);
                                    data.soundDd8 = AudioFX::Play((AudioFX::ID)65, 1.0f, 1.0f, true, false);
                                }
                                thrusted = true;
                                data.thrusting = true;
                            } else {
                                data.unknownDe0 = 1.0f;
                            }
                        } else {
                            if (!data.bounced && !data.unknownE01 && !data.jumping && !data.inGoo && !data.jumpUsed &&
                                data.airTicks <= 14 && !(data.stuck && data.unknownE25)) {
                                game->AddStat(28, 1);
                                data.gliding = false;
                                data.unknownE0e = false;
                                data.jumping = true;
                                data.jumpUsed = true;
                                data.jumpFinished = false;
                                data.onGround = false;
                                data.velocity.y =
                                    sackboy.jumpVel + game->config.jumpVelocityPerLevel * (float)(int)state->upgradeLevel[5];
                                data.position.y += data.velocity.y;
                                data.jumpTicks = 0;
                                AudioFX::Play((AudioFX::ID)(47 + VeryRandom::Get() % 5), 1.0f, 1.0f, false, false);
                                wasGliding = false;
                            }
                            if (wasGliding || data.velocity.y < 0.0f) {
                                if (HasPickup(PICKUP_GLIDER)) {
                                    data.gliding = true;
                                    data.unknownE0e = true;
                                    data.bounced = false;
                                    data.jumping = false;
                                }
                            }
                        }
                    }
                }
                data.touchTicks++;
            } else {
                if (data.unknownE00) {
                    if (data.touchTicks >= 1)
                        data.unknownE00 = false;
                }
                data.touchTicks = 0;
                data.unknownE01 = false;
                data.unknownE02 = false;
                data.jumpUsed = false;
                if (HasPickup(PICKUP_JETPACK)) {
                    if (data.soundDdc) {
                        data.unknownDe0 = 1.0f;
                        data.soundDdc->Stop();
                        data.soundDdc = 0;
                    }
                    if (!data.soundDd8) {
                        AudioFX::Play((AudioFX::ID)63, 1.0f, 1.0f, false, false);
                        data.soundDd8 = AudioFX::Play((AudioFX::ID)65, 1.0f, 1.0f, true, false);
                    }
                }
            }
        }
    }

    if (HasPickup(PICKUP_JETPACK)) {
        // The jetpack stays above the ground by itself.
        if (data.position.y < 1.0f && !thrusted) {
            data.velocity.y += jetpack.flyThrustAccel * 0.75f;
            data.world->AddJetpackSmoke(FVec3(data.position.x - 0.2f, data.position.y + 0.3f, 4.0f),
                                        FVec3(-1.1f, -1.5f, 0.0f));
            StartLoop(data.soundDdc, 66);
            if (data.soundDdc) {
                data.unknownDe0 += 0.01f;
                data.soundDdc->SetPitch(data.unknownDe0);
            }
            if (!data.soundDd8) {
                AudioFX::Play((AudioFX::ID)63, 1.0f, 1.0f, false, false);
                data.soundDd8 = AudioFX::Play((AudioFX::ID)65, 1.0f, 1.0f, true, false);
            }
            data.thrusting = true;
        }
        // The arrow points to the path of bubbles.
        if (data.bubbleHeightCount >= 1) {
            float bubbleHeight = data.bubbleHeightSum / (float)data.bubbleHeightCount;
            float range = AppMain::GetGame()->config.guideArrowSafeRange;
            float middle = data.position.y + sackboy.halfHeight;
            if (bubbleHeight > middle + range) {
                game->showsGuideArrow = true;
                game->guideArrowUp = true;
            } else if (bubbleHeight < middle - range) {
                game->showsGuideArrow = true;
                game->guideArrowUp = false;
            } else {
                game->showsGuideArrow = false;
            }
        } else {
            game->showsGuideArrow = false;
        }
        data.bubbleHeightSum = 0.0f;
        data.bubbleHeightCount = 0;
    } else {
        StopLoop(data.soundDdc);
        if (data.soundDd8) {
            AudioFX::Play((AudioFX::ID)64, 1.0f, 1.0f, false, false);
            data.soundDd8->Stop();
            data.soundDd8 = 0;
        }
        game->showsGuideArrow = false;
    }

    if (data.jumping) {
        if (data.touchHeld) {
            data.jumpTicks++;
            if (data.jumpTicks < sackboy.jumpVelTick) {
                data.velocity.y += sackboy.jumpVelExtend;
            } else if (data.jumpTicks == sackboy.jumpVelTick) {
                game->AddStat(29, 1);
                if (data.pickupTime[PICKUP_GLIDER] <= 0.0f)
                    data.jumpFinished = true;
            }
        } else if (!data.unknownE01) {
            data.unknownE01 = true;
        }
    } else {
        data.jumpFinished = false;
    }

    AdvanceAnimation(deltaTime);

    if (data.deathTicks >= 1) {
        data.velocity.x = 0.0f;
        data.deathTicks--;
        if (data.deathTicks == 0) {
            if (data.electrocuted) {
                AudioFX::Play((AudioFX::ID)41, 1.0f, 1.0f, false, false);
                AppMain::GetParticleSystem()->Add(23, Raise(data.position, 0.0f), FVec3(0.0f, 0.0f, 0.0f), 50);
            }
            data.unknownE0a = true;
            data.velocity.x = 0.0f;
        }
    } else if (!data.unknownE0a && !data.unknownE30) {
        data.position.y += data.velocity.y;
        if (HasPickup(PICKUP_JETPACK)) {
            data.velocity.x += jetpack.speedAccelX;
            if (data.velocity.x < jetpack.speedMinX)
                data.velocity.x += jetpack.speedAccelStartX;
            data.velocity.y += jetpack.gravity;
        } else {
            if (!data.bounced) {
                data.velocity.x += sackboy.speedAccelX;
                if (data.velocity.x < sackboy.speedMinX)
                    data.velocity.x += sackboy.speedAccelStartX;
            }
            data.velocity.y += sackboy.gravity;
            if (data.gliding) {
                data.swoop += sackboy.gliderSwoopRate * deltaTime;
                if (data.swoop > 1.0f)
                    data.swoop = 0.0f;
                if (data.swoop < 1.0f)
                    data.velocity.y = sinf((data.swoop - 0.5f) * 2.0f * 3.14159f) * sackboy.gliderSwoopAmount -
                                      sackboy.gliderFallVelocity;
                float angle = atan2f(data.velocity.y * 0.5f, data.velocity.x) * 57.295826f - sackboy.gliderRotate;
                data.glideAngle += (angle - data.glideAngle) * 0.1f;
            } else {
                data.swoop = 0.0f;
                data.glideAngle += (0.0f - data.glideAngle) * 0.01f;
            }
        }
    }

    data.onGround = false;
    if (HasPickup(PICKUP_JETPACK)) {
        if (data.velocity.y > jetpack.speedMaxY)
            data.velocity.y = jetpack.speedMaxY;
        if (data.velocity.y < jetpack.speedMaxNY)
            data.velocity.y = jetpack.speedMaxNY;
        if (data.velocity.x > jetpack.maxIncreasingSpeed)
            data.velocity.x = jetpack.maxIncreasingSpeed;
    } else {
        if (!data.bounced) {
            if (data.velocity.y > sackboy.speedMaxY)
                data.velocity.y = sackboy.speedMaxY;
            if (data.velocity.y < sackboy.speedMaxNY)
                data.velocity.y = sackboy.speedMaxNY;
            if (HasPickup(PICKUP_GLIDER)) {
                if (data.velocity.x > sackboy.gliderSpeedMax)
                    data.velocity.x = sackboy.gliderSpeedMax;
            }
        }
        // The run gets faster and faster, except in the tutorial.
        bool tutorial = game->world->tutorialActive;
        bool credits = AppMain::GetCreditsActive();
        if (!(tutorial & !credits))
            data.speedMax += sackboy.accelIncreasingSpeed;
        if (data.speedMax > sackboy.maxIncreasingSpeed)
            data.speedMax = sackboy.maxIncreasingSpeed;
        float speed = data.speedMax * data.warmUp;
        if (data.velocity.x > speed && !data.bounced)
            data.velocity.x = speed;
        data.warmUp += sackboy.warmUpAccel;
        if (data.warmUp > 1.0f)
            data.warmUp = 1.0f;
    }
    if (data.dashTicks >= 1) {
        // ORIGINAL BEHAVIOR: the strength does not depend on the level of the upgrade, only how long it lasts.
        int level = state->upgradeLevel[6];
        float part = (float)data.dashTicks /
                     (float)(game->config.dashTicks + game->config.dashTicksPerLevel * level);
        data.velocity.x +=
            data.velocity.x * (part * (game->config.dashVelocityScalar + game->config.dashVelocityScalarPerLevel));
    }

    if (data.stuck) {
        // Sackboy slows down, and is then carried along by the prop.
        data.velocity.x += sackboy.stickyX * -2.0f;
        if (data.velocity.x < 0.0f)
            data.velocity.x = 0.0f;
        if (!data.unknownE26) {
            if (data.velocity.x < 0.01f) {
                data.standingOnX = data.standingOn->GetPosWorldSpace().x;
                data.unknownE26 = true;
            }
        }
        if (data.unknownE26)
            data.world->Nudge(data.standingOn->GetPosWorldSpace().x - data.standingOnX);
        if (data.standingOn->unknown87)
            Unsticky(data.standingOn);
    }
    if (data.inGoo) {
        data.velocity.x *= sackboy.gooX;
        if (data.velocity.x < 0.0f)
            data.velocity.x = 0.0f;
    }
    if (data.position.y <= 0.0f) {
        data.position.y = 0.0f;
        data.velocity.y = 0.0f;
        data.jumping = false;
        data.jumpFinished = false;
        data.bounced = false;
        data.onGround = true;
        data.unknownE0e = false;
        data.airTicks = 0;
        data.unknownE01 = false;
    }

    if (!data.unknownE0a && data.deathTicks == 0 && !HasPickup(PICKUP_JETPACK)) {
        // The ground and the props over and under him.
        int surfaceAbove = -1, surfaceBelow = -1, surfaceDeep = -1, surfaceAhead = -1;
        float slopeAbove = 0.0f, slopeBelow = 0.0f, slopeDeep = 0.0f;
        Prop *propAbove = 0, *propBelow = 0, *propAhead = 0, *propInWay = 0;
        bool hurt = false;
        {
            float y = data.position.y + sackboy.halfHeight;
            float above = data.world->CollideVertical(data.position.x, y, y + sackboy.halfHeight, surfaceAbove, slopeAbove);
            float below = data.world->CollideVertical(data.position.x, y, y - sackboy.halfHeight, surfaceBelow, slopeBelow);
            float deep =
                data.world->CollideVertical(data.position.x, y, y + sackboy.halfHeight * -1.5f, surfaceDeep, slopeDeep);
            FVec2 middle(data.position.x, y);
            FVec2 up(0.0f, sackboy.halfHeight);
            BoxIntersection sideAbove = BOX_NONE, sideBelow = BOX_NONE;
            float aboveProp =
                y + data.world->CollideProps(middle, middle + up, propAbove, &sideAbove, true, 16);
            float belowProp =
                y - data.world->CollideProps(middle, middle - up, propBelow, &sideBelow, true, 16);
            if (propAbove && surfaceAbove == -1)
                above = aboveProp;
            if (propBelow && surfaceBelow == -1)
                below = belowProp;
            if (propAbove && aboveProp < above)
                above = aboveProp;
            if (propBelow && belowProp > below)
                below = belowProp;
            if (data.inGoo && surfaceDeep == SURFACE_GOO) {
                if (deep > -10000.0f) {
                    below = deep;
                    surfaceBelow = SURFACE_GOO;
                    data.position.y = deep;
                }
            }
            if (below >= 0.0f) {
                data.bounced = false;
                if (propBelow && propBelow != propInWay) {
                    if (IsDeadly(propBelow)) {
                        propBelow->ResolveCollision();
                        hurt = true;
                    }
                    if (propBelow->flags & PROP_FLAG_STICKY) {
                        if (data.standingOn != propBelow) {
                            data.standingOn = propBelow;
                            data.stuck = true;
                            data.unknownE25 = (propBelow->flags & PROP_FLAG_NO_JUMP) != 0;
                        }
                    } else if (propBelow->flags & PROP_FLAG_LETS_GO) {
                        Unsticky(propBelow);
                    }
                    if (!data.stuck && IsBouncePad(propBelow) && sideBelow == BOX_TOP)
                        BouncePad(propBelow);
                }
                data.position.y = below;
                if (!data.bounced) {
                    float upwards = 0.0f;
                    if (data.velocity.x > 0.0f && slopeBelow < 0.0f) {
                        float slope = data.velocity.y / data.velocity.x;
                        if (slope < slopeBelow)
                            slope = slopeBelow;
                        upwards = data.velocity.x * slope;
                    }
                    if (propBelow)
                        upwards = propBelow->velocity.y;
                    if (data.velocity.y < upwards)
                        data.velocity.y = upwards;
                }
                Land(data);
            } else if (above >= 0.0f) {
                if (propAbove && propAbove != propInWay) {
                    if (IsDeadly(propAbove)) {
                        propAbove->ResolveCollision();
                        hurt = true;
                    }
                    if (!data.stuck && IsBouncePad(propAbove) && sideAbove == BOX_TOP)
                        BouncePad(propAbove);
                }
                if (!hurt)
                    data.position.y = above + sackboy.halfHeight * -2.0f;
                if (!data.bounced) {
                    float upwards = propAbove ? propAbove->velocity.y : 0.0f;
                    if (data.velocity.y > upwards)
                        data.velocity.y = upwards;
                }
            }
        }

        // What is in front of him: walls push him back, together with the level.
        {
            float y = data.position.y + sackboy.halfHeight;
            float ahead = data.world->CollideHorizontal(data.position.x, data.position.x + (data.velocity.x > sackboy.halfWidth ? data.velocity.x : sackboy.halfWidth), y, surfaceAhead);
            FVec2 forward(sackboy.halfWidth, 0.0f);
            FVec2 middle(data.position.x, y);
            BoxIntersection sideAhead = BOX_NONE, sideInWay = BOX_NONE;
            float aheadProp = data.world->CollideProps(middle, middle + forward, propAhead,
                                                       &sideAhead, true, 16);
            data.world->CollideProps(middle, middle + data.velocity, propInWay, &sideInWay,
                                     true, 16);
            if (propAhead && surfaceAhead == -1)
                ahead = aheadProp;
            if (propAhead && aheadProp < ahead)
                ahead = aheadProp;
            if (ahead > -10000.0f) {
                data.velocity.x = 0.0f;
                data.world->Nudge(ahead - sackboy.halfWidth - data.position.x);
            }
            if (propInWay) {
                if (IsDeadly(propInWay)) {
                    propInWay->ResolveCollision();
                    hurt = true;
                }
                if (propInWay->flags & PROP_FLAG_STICKY) {
                    if (data.standingOn != propInWay) {
                        data.standingOn = propInWay;
                        data.stuck = true;
                        // ORIGINAL BEHAVIOR: asks the prop below him, which may not be there.
                        data.unknownE25 = (propBelow->flags & PROP_FLAG_NO_JUMP) != 0;
                    }
                } else if (propInWay->flags & PROP_FLAG_LETS_GO) {
                    Unsticky(propInWay);
                }
                if (!data.stuck && IsBouncePad(propInWay) && sideInWay == BOX_TOP)
                    BouncePad(propInWay);
            } else if (propAhead) {
                if (IsDeadly(propAhead)) {
                    propAhead->ResolveCollision();
                    hurt = true;
                }
                if (!data.stuck && IsBouncePad(propAhead) && sideAhead == BOX_TOP)
                    BouncePad(propAhead);
            }
        }

        // Over and under him once more, from where he is now.
        {
            // ORIGINAL BEHAVIOR: the surfaces that are found here are never looked at, only those from before.
            int newSurfaceAbove = -1, newSurfaceBelow = -1, newSurfaceDeep = -1;
            float y = data.position.y + sackboy.halfHeight;
            float above =
                data.world->CollideVertical(data.position.x, y, y + sackboy.halfHeight, newSurfaceAbove, slopeAbove);
            float below =
                data.world->CollideVertical(data.position.x, y, y - sackboy.halfHeight, newSurfaceBelow, slopeBelow);
            float deep = data.world->CollideVertical(data.position.x, y, y + sackboy.halfHeight * -1.5f, newSurfaceDeep,
                                                     slopeDeep);
            FVec2 middle(data.position.x, y);
            FVec2 up(0.0f, sackboy.halfHeight);
            BoxIntersection sideAbove = BOX_NONE, sideBelow = BOX_NONE;
            float aboveProp =
                y + data.world->CollideProps(middle, middle + up, propAbove, &sideAbove, true, 16);
            float belowProp =
                y - data.world->CollideProps(middle, middle - up, propBelow, &sideBelow, true, 16);
            if (propAbove && surfaceAbove == -1)
                above = aboveProp;
            if (propBelow && surfaceBelow == -1)
                below = belowProp;
            if (propAbove && aboveProp < above)
                above = aboveProp;
            if (propBelow && belowProp > below)
                below = belowProp;
            if (data.inGoo && surfaceDeep == SURFACE_GOO) {
                if (deep > -10000.0f) {
                    below = deep;
                    data.position.y = deep;
                }
            }
            if (below >= 0.0f) {
                data.position.y = below;
                if (!data.bounced) {
                    float upwards = 0.0f;
                    if (data.velocity.x > 0.0f && slopeBelow < 0.0f) {
                        float slope = data.velocity.y / data.velocity.x;
                        if (slope < slopeBelow)
                            slope = slopeBelow;
                        upwards = data.velocity.x * slope;
                    }
                    if (propBelow)
                        upwards = propBelow->velocity.y;
                    if (data.velocity.y < upwards)
                        data.velocity.y = upwards;
                }
                Land(data);
            } else if (above >= 0.0f) {
                if (propAbove && propAbove != propInWay) {
                    if (IsDeadly(propAbove)) {
                        propAbove->ResolveCollision();
                        hurt = true;
                    }
                    if (!data.stuck && IsBouncePad(propAbove) && sideAbove == BOX_TOP)
                        BouncePad(propAbove);
                }
                if (!hurt)
                    data.position.y = above + sackboy.halfHeight * -2.0f;
                if (!data.bounced) {
                    float upwards = propAbove ? propAbove->velocity.y : 0.0f;
                    if (data.velocity.y > upwards)
                        data.velocity.y = upwards;
                }
            }
        }

        if (surfaceAbove == SURFACE_ELECTRIC || surfaceBelow == SURFACE_ELECTRIC || surfaceAhead == SURFACE_ELECTRIC) {
            if (!data.world->IsElectricDisabled())
                DeadlyTouch(DEATH_ELECTROCUTED);
        } else if (hurt == true) {
            DeadlyTouch(DEATH_GENERIC);
        }

        // Goo makes him slow, and takes the pickups away.
        if (surfaceBelow == SURFACE_GOO && data.shieldTime <= 0.0f) {
            data.inGoo = true;
            data.dashTicks = 0;
            for (int i = 0; i < 4; i++) {
                if (data.pickupTime[i] > 0.0f) {
                    if (pickupSound)
                        pickupSound->Stop();
                    AudioFX::Play((AudioFX::ID)43, 1.0f, 1.0f, false, false);
                    AudioFX::Play((AudioFX::ID)41, 1.0f, 1.0f, false, false);
                    DumpPickup((CostumePickup)i);
                }
            }
        } else {
            data.inGoo = false;
        }

        // Steps, on the two frames of the animation on which a foot comes down.
        if (data.onGround) {
            u32 frame = anim.to.ticks >> anim.subFrameShift;
            if (data.inGoo) {
                if (frame == 0 || frame == 6)
                    AudioFX::Play((AudioFX::ID)(57 + rand() % 2), 1.0f, 1.0f, false, false);
            } else if (frame == 0 || frame == 3) {
                int step = 52 + rand() % 5;
                if (!data.unknownE10)
                    AudioFX::Play((AudioFX::ID)step, 1.0f, sackboy.footFallGain, false, false);
            }
        }

        if (touched & TOUCHED_GLIDER)
            CollectPickup(PICKUP_GLIDER);
        if (touched & TOUCHED_MAGNET)
            CollectPickup(PICKUP_MAGNET);
        if (touched & TOUCHED_ZAPPER)
            CollectPickup(PICKUP_ZAPPER);
        if (touched & TOUCHED_JETPACK) {
            CollectPickup(PICKUP_JETPACK);
            if (HasPickup(PICKUP_GLIDER))
                DumpPickup(PICKUP_GLIDER);
        }
        if (touched & TOUCHED_HEART) {
            AudioFX::Play((AudioFX::ID)7, 1.0f, 1.0f, false, false);
            data.tetherTime = 0.0f;
            data.tetherProp = 311;
            data.tetherPropState = -1;
            state->hearts++;
            state->dirty = true;
            game->AddStat(49, 1);
        }
        if (touched & (TOUCHED_STICKER | TOUCHED_FREEBIE))
            AudioFX::Play((AudioFX::ID)37, 1.0f, 1.0f, false, false);
        if (touched & TOUCHED_SPECIAL_STICKER)
            AudioFX::Play((AudioFX::ID)38, 1.0f, 1.0f, false, false);
        if (touched & TOUCHED_DEADLY)
            DeadlyTouch(DEATH_GENERIC);
        else if (touched & TOUCHED_ELECTRIC)
            DeadlyTouch(DEATH_ELECTROCUTED);
        else if (touched & TOUCHED_EXPLOSIVE)
            DeadlyTouch(DEATH_EXPLOSION);
        else if (touched & TOUCHED_SPIKES)
            DeadlyTouch(DEATH_SPIKED);

        if (!game->paused) {
            if (data.onGround)
                data.unknownFc0 = data.velocity.x;
            data.unknownFbc += data.unknownFc0;
            if (data.unknownFbc > 3.14159f * 2.0f)
                data.unknownFbc -= 3.14159f * 2.0f;
        }
    }

    data.world->cameraHeightTarget = data.position.y + 1.0f;
    UpdateNegativitron(deltaTime);
    if (data.gliding)
        StartLoop(data.soundDe4, 92);
    else
        StopLoop(data.soundDe4);
    if (HasPickup(PICKUP_MAGNET))
        StartLoop(data.soundDec, 93);
    else
        StopLoop(data.soundDec);
    if (data.shieldTime > 0.0f && data.shieldFlash >= 1.0f)
        StartLoop(data.soundDe8, 94);
    else
        StopLoop(data.soundDe8);
}

/** Draws Sackboy and what he wears into the shadow map. */
void Player::RenderShadow() {
    float angle = 0.0f;
    if (data.gliding)
        angle = data.glideAngle * 0.01745328f;
    u32 flags = 1 | 1 << faceLayer;
    float x = data.position.x;
    if (data.unknownE0a || data.deathTicks >= 1)
        x += data.unknownE14;
    Matrix44 matrix = Matrix44::Translation(FVec3(x, data.position.y, 0.0f));
    Matrix44 rotation = Matrix44::RotationZ(angle);
    AppMain::SetModelMatrix(rotation * matrix, 0.05f);
    for (int part = 0; part < COSTUME_PART_COUNT; part++) {
        if (m_costumeData[part].model)
            anim.Render(m_costumeData[part].model, m_costumeData[part].anim, 1, flags);
    }
    for (int i = 0; i < 4; i++) {
        if (data.pickupTime[i] > 0.0f) {
            if (data.pickupTime[i] < 2.0f && (data.pickupBlink[i] & 4))
                continue;
            AppMain::SetModelMatrix(data.pickupMatrices[i], 0.05f);
            data.pickupModels[i]->RenderSolid(PROGRAM_OF_MESH);
        }
    }
}

/** Moves and draws the fairy that gives the auto shield, with the trail of stars and the twinkles around her. */
void Player::RenderAutoShieldFairy(float deltaTime) {
    if (!AppMain::GetGame()->specialActive[1])
        return;
    FVec2 screen(0.0f, 0.0f);
    float size = data.world->pickupPauseBlend * 2.0f + 1.0f;
    FVec2 lag = data.velocity * 3.0f;
    if (AppMain::GetGame()->paused)
        return;

    FVec2 step = (data.fairyPosition - data.fairyWand - lag) * 0.1f;
    data.fairyWand.x += step.x;
    data.fairyWand.y += step.y;
    data.fairyPhase += deltaTime;
    if (data.fairyTicks >= 4) {
        data.fairyTicks = 0;
        if (data.autoShieldState == FAIRY_SHIELD_GIVEN) {
            if (data.fairyFrame <= 9)
                data.fairyFrame++;
        } else if (data.fairyFrame == 0) {
            data.fairyFrame = 1;
        } else if (data.fairyFrame >= 1) {
            data.fairyFrame = 0;
        }
    } else {
        data.fairyTicks++;
    }

    AppMain::Project(FVec3(data.fairyWand.x, data.fairyWand.y, 0.0f), screen);
    PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    // The pictures with the wand lie right behind the two of the flight.
    buffer->SetTexture(data.fairyFlyTextures[data.fairyFrame]);
    float width = size * 24.0f;
    FVec2 low = FVec2(-width, -width) - FVec2(24.0f, 24.0f);
    FVec2 high = FVec2(width, width) - FVec2(24.0f, 24.0f);
    buffer->AddQuad(FVec2(low.x + screen.x, low.y + screen.y), FVec2(high.x + screen.x, low.y + screen.y),
                    FVec2(high.x + screen.x, high.y + screen.y), FVec2(low.x + screen.x, high.y + screen.y),
                    FVec2(0.0f, 0.0f), FVec2(1.0f, 0.0f), FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), 0xffffffff, 0xffffffff,
                    0xffffffff, 0xffffffff);

    buffer->SetTexture(data.starTexture);
    float half = size * 8.0f;
    for (int i = 0; i < 9; i++) {
        data.starPositions[i].x -= deltaTime * 3.0f;
        if (data.starPositions[i].x < data.fairyWand.x - 2.5f) {
            data.starPositions[i].x = data.fairyWand.x - VeryRandom::GetRange(0.35f, 0.15f);
            data.starPositions[i].y = data.fairyWand.y + VeryRandom::GetRange(-0.15f, 0.15f);
            data.starTurns[i] = VeryRandom::GetRange(0.0f, 8.0f);
            data.starFlags[i] = true;
            data.starTimes[i] = 0.0f;
            data.starLifetimes[i] = VeryRandom::GetRange(2.0f, 7.0f);
        }
        if (data.autoShieldState <= FAIRY_HERE && data.starTimes[i] < 1.0f && data.starFlags[i]) {
            // ORIGINAL BEHAVIOR: takes the speed of another star, counted from the other end.
            data.starTimes[i] += data.starLifetimes[8 - i] * deltaTime;
            if (data.starTimes[i] > 1.0f) {
                data.starTimes[i] = 1.0f;
                data.starFlags[i] = false;
            }
        }
        if (!data.starFlags[i]) {
            data.starTimes[i] -= data.starLifetimes[i] * deltaTime;
            if (data.starTimes[i] < 0.0f)
                data.starTimes[i] = 0.0f;
        }
        float alpha = data.starTimes[i];
        data.starPositions[i].y += (data.fairyWand.y - data.starPositions[i].y) * 0.01f;
        AppMain::Project(FVec3(data.starPositions[i].x, data.starPositions[i].y, 0.0f), screen);
        float scale = data.starTimes[i];
        float turn = data.starTurns[i];
        // The corners are at (half, turn) from the middle, turned by a quarter each, so a turned star is bigger too.
        FVec2 p0 = FVec2(turn - half, -half - turn) * scale;
        FVec2 p1 = FVec2(half + turn, turn - half) * scale;
        FVec2 p2 = FVec2(half - turn, half + turn) * scale;
        FVec2 p3 = FVec2(-half - turn, half - turn) * scale;
        FVec2 centre = screen - FVec2(24.0f, 24.0f);
        u32 colour = 0xffffff | (int)(alpha * 255.0f) << 24;
        buffer->AddQuad(centre + p0, centre + p1, centre + p2, centre + p3, FVec2(0.0f, 0.0f), FVec2(1.0f, 0.0f),
                        FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), colour, colour, colour, colour);
    }

    buffer->SetTexture(data.twinkleTexture);
    for (int i = 0; i < 5; i++) {
        data.twinkle1118[i] -= deltaTime * 3.0f;
        if (data.twinkle1118[i] < 0.01f) {
            data.twinklePositions[i] = FVec2(VeryRandom::GetRange(-0.4f, 0.1f), VeryRandom::GetRange(-0.1f, 0.4f));
            data.twinkle1118[i] = 1.0f;
        }
        float life = data.twinkle1118[i];
        data.twinkle1104[i] = life;
        AppMain::Project(FVec3(data.fairyWand.x + data.twinklePositions[i].x,
                               data.fairyWand.y + data.twinklePositions[i].y, 0.0f), screen);
        float turn = data.twinkle1104[i];
        float half = size * 8.0f * life;
        FVec2 middle(8.0f, 8.0f);
        FVec2 p0 = FVec2(turn - half, -half - turn) - middle;
        FVec2 p1 = FVec2(half + turn, turn - half) - middle;
        FVec2 p2 = FVec2(half - turn, half + turn) - middle;
        FVec2 p3 = FVec2(-half - turn, half - turn) - middle;
        u32 colour = 0xffffff | (int)(life * 255.0f) << 24;
        buffer->AddQuad(screen + p0, screen + p1, screen + p2, screen + p3, FVec2(0.0f, 0.0f), FVec2(1.0f, 0.0f),
                        FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), colour, colour, colour, colour);
    }
}

/** Draws Sackboy and everything around him that is solid: the pod he comes out of, what he wears, the shield and the
 *  string. It also chooses his animation, and moves the ribbons behind the glider. */
void Player::Render(float deltaTime) {
    Game* game = AppMain::GetGame();
    if (data.world) {
        if (data.unknownE0a && !(data.world->unknown2574 >= 1.0f))
            return;
        if (data.world->unknown188)
            return;
    }
    if (!game->paused) {
        data.runTime -= data.velocity.x;
        data.ribbons[0]->Translate(FVec3(-data.velocity.x, 0.0f, 0.0f));
        data.ribbons[1]->Translate(FVec3(-data.velocity.x, 0.0f, 0.0f));
    }

    if (data.usedContinue || game->canHeadStart) {
        // The pod. With a head start he goes back into it, and comes out in another place.
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(data.runTime, 0.0f, 0.0f)), 0.05f);
        spawnAnim.Render(data.spawnModel, data.spawnData, 255, 0xffffffff);
        if (data.runTime <= 3.0f && game->HasHeadStartToUse()) {
            if (!data.leaving)
                AudioFX::Play((AudioFX::ID)28, 1.0f, 1.0f, false, false);
            data.leaving = true;
        } else if (data.leaving && anim.to.clip == 36 && anim.finished) {
            data.leaving = false;
            float distance = 0.0f;
            float speed = 0.0f;
            if (game->specialActive[2]) {
                data.world->InitHeadStart(1);
                distance = game->config.headStartDistanceAvalonia;
                speed = game->config.headStartSpeedAvalonia;
                game->bonusScore = game->config.headStartScoreAvalonia;
            }
            if (game->specialActive[3]) {
                data.world->InitHeadStart(2);
                distance = game->config.headStartDistanceCanyons;
                speed = game->config.headStartSpeedCanyons;
                game->bonusScore = game->config.headStartScoreCanyons;
            }
            data.world->UseContinue(true);
            game->AddDistance(distance);
            data.speedMax = speed;
            data.warmUp = sackboy.warmUpScalar;
        }
        if (data.runTime < 0.0f)
            data.unknownE00 = false;
        if (data.runTime < -6.0f) {
            data.usedContinue = false;
            game->canHeadStart = false;
            data.runTime = 0.0f;
        }
    }
    if (game->gameStart) {
        AppMain::SetModelMatrix(Matrix44::Identity(), 0.05f);
        anim40.Render(data.stickersModel, data.bodyData, 255, 0xffffffff);
    }

    float x = data.position.x;
    if ((data.unknownE0a || data.deathTicks >= 1) && !game->postRaceScreenActive)
        x += data.unknownE14;
    FVec3 position(x, data.position.y, 0.0f);
    anim.reversed = false;
    float angle = 0.0f;
    if (data.gliding)
        angle = data.glideAngle * 0.01745328f;

    if (!(data.world->pickupPauseTime > 0.0f)) {
        if (game->introScreenActive) {
            anim.SetClip(4, false);
        } else if (game->gameStart) {
            anim.SetClip(5, false);
        } else if (data.world->unknown2574 >= 1.0f) {
            // At the results: from time to time he does something else for once.
            static float idleTime = 2.0f;
            if (idleTime < 0.0f) {
                if (anim.to.clip == 0) {
                    VeryRandom::Get();
                    anim.SetClip(1, false);
                } else if (anim.finished) {
                    idleTime = VeryRandom::GetRange(0.0f, 4.25f);
                    anim.SetClip(0, false);
                }
            } else {
                idleTime -= deltaTime;
            }
        } else if (data.deathTicks >= 1) {
            if (data.electrocuted)
                anim.SetClip(30, false);
            else if (data.exploded)
                anim.SetClip(31, false);
            else if (data.spiked)
                anim.SetClip(33, false);
            else if (data.died)
                anim.SetClip(33, false);
            else if (data.caught)
                anim.SetClip(34, false);
        } else if (data.jetpackOn) {
            if (HasPickup(PICKUP_JETPACK)) {
                if (anim.to.clip != 19)
                    anim.SetClip(19, false);
                if (anim.finished) {
                    anim.SetClip(16, false);
                    data.jetpackOn = false;
                }
            } else {
                if (anim.to.clip != 18)
                    anim.SetClip(18, false);
                if (anim.finished)
                    data.jetpackOn = false;
            }
        } else if (HasPickup(PICKUP_JETPACK)) {
            if (data.thrusting)
                anim.SetClip(17, false);
            else
                anim.SetClip(16, false);
        } else if (data.gliding) {
            anim.SetClip(13, false);
        } else if (data.dashTicks >= 1) {
            if (HasPickup(PICKUP_GLIDER)) {
                anim.SetClip(12, false);
            } else if (anim.to.clip != 10 && anim.to.clip != 11) {
                if (data.airTicks >= 3)
                    anim.SetClip(11, false);
                else
                    anim.SetClip(10, false);
            }
        } else if (data.jumpFinished) {
            if (anim.to.clip != 15)
                anim.SetClip(23, false);
            if (anim.finished)
                anim.SetClip(15, false);
        } else if (data.jumping) {
            if (anim.to.clip != 15)
                anim.SetClip(14, false);
            if (anim.finished)
                anim.SetClip(15, false);
        } else if (data.stuck) {
            anim.SetClip(25, false);
        } else if (data.spawnTime > 0.0f) {
            anim.SetClip(35, false);
        } else if (data.leaving && data.runTime <= 3.0f) {
            anim.SetClip(36, false);
        } else if (data.bounced) {
            anim.SetClip(data.jumpClip, false);
        } else if (anim.to.clip == 23 && anim.to.ticks >> anim.subFrameShift < 6) {
        } else if (data.unknownE0e && !data.onGround) {
            anim.SetClip(15, false);
        } else if (data.inGoo) {
            anim.SetClip(9, false);
        } else {
            // Running, at three speeds. ORIGINAL BEHAVIOR: this looks at the time in the animation, where the number
            // of the animation was probably meant, so changing speed mostly starts the new animation from its start.
            if (anim.to.ticks == 6 || anim.to.ticks == 7)
                SetTargetClipSync(ANIM_CLIP_RUN + data.runClip, false);
            else
                anim.SetClip(ANIM_CLIP_RUN + data.runClip, false);
            data.runClip = 0;
            if (data.velocity.x > sackboy.runClipSpeed1)
                data.runClip = 1;
            if (data.velocity.x > sackboy.runClipSpeed2)
                data.runClip = 2;
        }
    }

    u32 mask = 1 | 1 << faceLayer;
    Matrix44 translation = Matrix44::Translation(position);
    Matrix44 rotation = Matrix44::RotationZ(angle);
    AppMain::SetModelMatrix(rotation * translation, 0.05f);
    for (int part = 0; part < COSTUME_PART_COUNT; part++) {
        if (m_costumeData[part].model)
            anim.Render(m_costumeData[part].model, m_costumeData[part].anim, 1, mask);
    }
    for (int part = 0; part < COSTUME_PART_COUNT; part++) {
        if (m_costumeData[part].model)
            anim.Render(m_costumeData[part].model, m_costumeData[part].anim, 0xfe, mask);
    }

    for (int i = 0; i < 4; i++) {
        Matrix44 matrix = anim.GetCurrentMatrix(m_costumeData[COSTUME_BODY].anim, Data::m_pickupTransform[i]);
        data.pickupMatrices[i].Row(0) = matrix.Row(0);
        data.pickupMatrices[i].Row(1) = matrix.Row(1);
        data.pickupMatrices[i].Row(2) = matrix.Row(2);
        data.pickupMatrices[i].Row(3) = matrix.Row(3);
        FVec3& place = *(FVec3*)data.pickupMatrices[i].m[3];
        place = place * 0.05f + FVec3(data.position.x, data.position.y, 0.0f);
        if (data.pickupTime[i] > 0.0f) {
            if (data.pickupTime[i] < 2.0f) {
                if (!game->paused)
                    data.pickupBlink[i]++;
                if (data.pickupBlink[i] & 4)
                    continue;
            }
            AppMain::SetModelMatrix(data.pickupMatrices[i], 0.05f);
            data.pickupModels[i]->RenderAll(PROGRAM_OF_MESH);
        }
    }

    if (!game->paused) {
        // The ribbons get lighter and darker, and turn around now and then at random.
        static int ribbonShade = 127;
        static int ribbonShadeStep = 8;
        Vectormath::Aos::Matrix4 glider(data.pickupMatrices[PICKUP_GLIDER]);
        Vectormath::Aos::Vector4 left0 = TransformPoint(glider, FVec3(-0.9f, 0.4f, -0.3f));
        Vectormath::Aos::Vector4 left1 = TransformPoint(glider, FVec3(-0.3f, 0.25f, -0.3f));
        Vectormath::Aos::Vector4 right0 = TransformPoint(glider, FVec3(0.9f, 0.4f, -0.3f));
        Vectormath::Aos::Vector4 right1 = TransformPoint(glider, FVec3(0.3f, 0.25f, -0.3f));
        FVec3 up(0.0f, 0.01f, 0.0f);
        FVec3 down(0.0f, -0.01f, 0.0f);
        ribbonShade += ribbonShadeStep;
        if (ribbonShade > 255) {
            ribbonShade = 255;
            ribbonShadeStep = -8;
        } else if (ribbonShade < 31) {
            ribbonShade = 31;
            ribbonShadeStep = 8;
        }
        if ((VeryRandom::Get() & 15) == 1)
            ribbonShadeStep = -ribbonShadeStep;
        u32 colour = 0;
        if (data.gliding)
            colour = ribbonShade | ribbonShade << 8 | ribbonShade << 16;
        data.ribbons[0]->AddSection(left0.GetXYZ(), left1.GetXYZ(), up, down, colour);
        data.ribbons[1]->AddSection(right0.GetXYZ(), right1.GetXYZ(), up, down, colour);
    }

    if (data.shieldFlash > 0.0f) {
        static int shieldBlink = 0;
        bool blinkedOff = false;
        if (!AppMain::GetGame()->paused && data.shieldTime < 2.0f) {
            shieldBlink++;
            blinkedOff = (shieldBlink & 4) != 0;
        }
        if (!blinkedOff) {
            FVec3 body = anim.GetCurrentTrans(m_costumeData[COSTUME_BODY].anim, Data::m_pickupTransform[PICKUP_JETPACK]);
            static FVec2 scroll;
            if (!game->paused) {
                scroll.x += 0.02f;
                scroll.y += 0.02f;
            }
            if (scroll.x > 10.0f)
                scroll.x = 0.0f;
            ParamTable* parameters = Shaders::GetProgram(Shaders::GENERIC_VERTEX_TEX_SIMPLE_ELECTRIC)->paramTable;
            parameters->Set(ParamTable::kTranslateUV, &scroll);
            parameters->Set(ParamTable::kTex1, shieldUvTexture);
            parameters->Set(ParamTable::kTex2, shieldFxTexture);
            // It grows a little too big first, and then to its size.
            float part = data.shieldFlash * -1.5f + 1.0f;
            float scale = (1.0f - Abs(part * (part * part))) * 1.1428f * 1.25f;
            float shieldX = data.position.x;
            if (data.deathTicks >= 1)
                shieldX += data.unknownE14;
            FVec3 centre(shieldX + game->config.shieldOffset.x,
                         data.position.y + game->config.shieldOffset.y + sackboy.halfHeight,
                         game->config.shieldOffset.z + body.z * 0.05f);
            Matrix44 shieldTranslation = Matrix44::Translation(centre);
            Matrix44 shieldRotation = Matrix44::RotationZ(-data.unknownFbc);
            glDepthMask(GL_FALSE);
            AppMain::SetModelMatrix(shieldRotation * shieldTranslation, scale * 1.2f);
            data.shieldModel->RenderBlended(PROGRAM_OF_MESH);
            AppMain::SetModelMatrix(shieldTranslation, scale * 1.2f);
            data.shieldHighlightModel->RenderBlended(PROGRAM_OF_MESH);
            glDepthMask(GL_TRUE);
        }
    }

    if (data.tether && !AppMain::GetGame()->postRaceScreenActive) {
        AppMain::SetModelMatrix(Matrix44::Identity(), 1.0f);
        data.tether->Render(AppMain::GetTetherTex());
    }

    if (HasPickup(PICKUP_MAGNET) && !AppMain::GetGame()->paused) {
        // The rings of the magnet turn faster while it pulls at something.
        float accel = game->config.magnetRotateAccel;
        float speed0, speed1;
        if (data.unknownE0f) {
            speed0 = game->config.magnetRotateActive;
            speed1 = game->config.magnetRotateActive2;
        } else {
            speed0 = game->config.magnetRotateIdle;
            speed1 = game->config.magnetRotateIdle2;
        }
        if (data.magnetRingSpeeds[0] < speed0)
            data.magnetRingSpeeds[0] += accel;
        if (data.magnetRingSpeeds[0] > speed0)
            data.magnetRingSpeeds[0] -= accel;
        if (data.magnetRingSpeeds[1] < speed1)
            data.magnetRingSpeeds[1] += accel;
        if (data.magnetRingSpeeds[1] > speed1)
            data.magnetRingSpeeds[1] -= accel;
        data.magnetRingAngles[0] += data.magnetRingSpeeds[0];
        if (data.magnetRingAngles[0] > 6.28318f)
            data.magnetRingAngles[0] -= 6.28318f;
        data.magnetRingAngles[1] += data.magnetRingSpeeds[0];
        if (data.magnetRingAngles[1] > 6.28318f)
            data.magnetRingAngles[1] -= 6.28318f;
        data.magnetRingAngles[2] += data.magnetRingSpeeds[1];
        if (data.magnetRingAngles[2] > 6.28318f)
            data.magnetRingAngles[2] -= 6.28318f;
        data.magnetRingAngles[3] += data.magnetRingSpeeds[1];
        if (data.magnetRingAngles[3] > 6.28318f)
            data.magnetRingAngles[3] -= 6.28318f;
    }
}

/** Draws what lies over everything else around Sackboy: the rings of the magnet, the ribbons, the Negativitron and the
 *  fairy. */
void Player::RenderAlpha(float deltaTime) {
    ParamTable* parameters = AppMain::GetParamTable();
    FVec3 black(0.0f, 0.0f, 0.0f);
    FVec3 white(1.0f, 1.0f, 1.0f);
    parameters->Set(ParamTable::kLightCol, &black);
    if (HasPickup(PICKUP_MAGNET)) {
        AppMain::SetReflectParams();
        PlayerState* state = AppMain::GetPlayerState();
        float reach = AppMain::GetGame()->config.magnetDistPerUpgradeLevel * (float)state->upgradeLevel[PICKUP_MAGNET];
        reach = AppMain::GetGame()->config.magnetDistMax + reach;
        float x = data.position.x;
        if (data.unknownE0a || data.deathTicks >= 1)
            x += data.unknownE14;
        Matrix44 translation = Matrix44::Translation(
            FVec3(x + sackboy.pickupOffset, data.position.y + sackboy.halfHeight, 0.0f));
        // The rings start at the reach of the magnet and shrink to nothing, while they get brighter. Every new one is
        // turned at random. Slow devices get only one of each kind.
        static float ringTimes[2] = {0.0f, 0.5f};
        static float ringLayer2Times[2] = {0.25f, 0.75f};
        Game* game = AppMain::GetGame();
        float step = (data.unknownE0f ? AppMain::GetGame()->config.magnetPulseActive : game->config.magnetPulseIdle) *
                     deltaTime;
        int device = Resource::GetDevice();
        for (int i = device < 10 ? 1 : 0; i < 2; i++) {
            if (!AppMain::GetGame()->paused) {
                ringTimes[i] += step;
                if (ringTimes[i] > 1.0f) {
                    ringTimes[i] -= 1.0f;
                    data.magnetRingAngles[i] = VeryRandom::GetRange(0.0f, 6.28318f);
                }
            }
            float time = ringTimes[i];
            static FVec3 ambient;
            static FVec3 alpha;
            ambient = FVec3(time * 0.5f, time * 0.5f, time * 0.5f);
            float size = 1.0f - time;
            float radius = reach * size;
            float bright = 1.0f - size * size;
            alpha = FVec3(bright, bright, bright);
            parameters->Set(ParamTable::kAmbientCol, &ambient);
            parameters->Set(ParamTable::kReflectAlpha, &alpha);
            Matrix44 rotation = Matrix44::RotationZ(data.magnetRingAngles[i]);
            AppMain::SetModelMatrix(rotation * translation, radius * 0.1f);
            data.magnetRingModel->RenderBlendedAndRefracting(PROGRAM_OF_MESH);
        }
        game = AppMain::GetGame();
        step = (data.unknownE0f ? AppMain::GetGame()->config.magnetPulseActive2 : game->config.magnetPulseIdle2) *
               deltaTime;
        int count = device < 10 ? 1 : 2;
        for (int i = 0; i < count; i++) {
            if (!AppMain::GetGame()->paused) {
                ringLayer2Times[i] += step;
                if (ringLayer2Times[i] > 1.0f) {
                    ringLayer2Times[i] -= 1.0f;
                    data.magnetRingAngles[i + 2] = VeryRandom::GetRange(0.0f, 6.28318f);
                }
            }
            float time = ringLayer2Times[i];
            static FVec3 ambient;
            static FVec3 alpha;
            ambient = FVec3(time * 0.5f, time * 0.5f, time * 0.5f);
            float size = 1.0f - time;
            float radius = reach * size;
            float bright = 1.0f - size * size;
            alpha = FVec3(bright, bright, bright);
            parameters->Set(ParamTable::kAmbientCol, &ambient);
            parameters->Set(ParamTable::kReflectAlpha, &alpha);
            Matrix44 rotation = Matrix44::RotationZ(data.magnetRingAngles[i + 2]);
            AppMain::SetModelMatrix(rotation * translation, radius * 0.1f);
            data.magnetRingLayer2Model->RenderBlendedAndRefracting(PROGRAM_OF_MESH);
        }
    }
    AppMain::SetModelMatrix(Matrix44::Identity(), 1.0f);
    parameters->Set(ParamTable::kAmbientCol, &white);
    data.ribbons[0]->Render();
    data.ribbons[1]->Render();
    AppMain::SetDefaultLights();
    RenderAlphaNegativitron();
    RenderAutoShieldFairy(deltaTime);
}
