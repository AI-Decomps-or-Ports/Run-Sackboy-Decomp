#include "Player.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Analytics.h"
#include "Engine.h"
#include "PlayerState.h"
#include "Prefab.h"
#include "Stickers.h"
#include "World.h"

CostumeData Player::m_costumeData[COSTUME_PART_COUNT];
CostumeData Player::m_costumeDataAsync[COSTUME_PART_COUNT];
GenericModel* Player::m_pModelPickup[4];
int Player::m_tetherTransformIndexRight;
int Player::m_tetherTransformIndexLeft;
int Player::m_gliderTransformIndex;
int Player::m_jetpackTransformIndex;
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
    data.shieldTime = AppMain::GetGame()->shieldTimeHeart;
    AudioFX::Play((AudioFX::ID)10, 1.0f, 1.0f, false, false);
    data.autoShieldState = FAIRY_SHIELD_GIVEN;
    AppMain::GetGame()->StartCameraPickupPause();
}

void Player::DumpPickup(CostumePickup pickup) {
    data.pickupCount--;
    data.world->AddVehicleExplode(50, FVec3(data.position.x, data.position.y, 0.0f), FVec3(0.0f, 0.0f, 0.0f));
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
    data.shieldTime = AppMain::GetGame()->shieldTime;
    AppMain::GetGame()->AddStat(61, 1);
    AudioFX::Play((AudioFX::ID)10, 1.0f, 1.0f, false, true);
}

void Player::CollectShieldAfterUsingHeart() { data.shieldTime = AppMain::GetGame()->shieldTimeHeart; }

void Player::CollectShieldAfterDeadlyTouchWithCostumePickup() { data.shieldTime = AppMain::GetGame()->shieldTimePickup; }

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
    data.tetherLength = 0.0f;
    PlayerState* state = AppMain::GetPlayerState();
    state->AddStat(51, 1);
    state->freebieCollected = true;
}

/** Flies in from the left, stays next to Sackboy and leaves once the shield has been used. */
void Player::UpdateAutoShieldFairy(float deltaTime) {
    switch (data.autoShieldState) {
    case FAIRY_COMING:
        if (data.fairyOffsetX < -0.1f)
            data.fairyOffsetX += deltaTime * 2.0f;
        else
            data.autoShieldState = FAIRY_HERE;
        break;
    case FAIRY_SHIELD_GIVEN:
        data.fairyPhase = 0.0f;
        data.autoShieldState = FAIRY_LEAVING;
        break;
    case FAIRY_LEAVING:
        if (data.fairyOffsetX > -3.0f)
            data.fairyOffsetX -= deltaTime * 2.0f;
        else
            AppMain::GetGame()->SetSpecialActive(1, false);
        break;
    }
    data.fairyPhase += deltaTime * 2.0f;
    data.fairyOffsetY = sinf(data.fairyPhase) * 0.2f + 1.25f;
    
    data.fairyPosition = FVec2(data.position.x, data.position.y) + FVec2(data.fairyOffsetX, data.fairyOffsetY);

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
    data.pickupTime[kind] = AppMain::GetGame()->pickupTime[kind][state->pickupLevel[kind]];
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
    if (state->pickupLevel[kind] < 5) {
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
    data.unknownE0d = false;
    data.unknownE0e = false;
    data.unknownE08 = false;
    memset(data.unknownE03, 0, sizeof(data.unknownE03));
    data.unknownE05 = false;
    data.unknownE3a = false;
    data.unknownE3b = false;
    data.dashTicks = 0;
    data.deathTicks = 0;
    data.unknownE0c = true;
    data.pickupCount = 0;
    data.shieldTime = 0.0f;
    for (int i = 0; i < 4; i++)
        data.pickupTime[i] = 0.0f;
    data.unknownE0b = false;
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
    data.unknownE08 = true;
    data.unknownE0d = false;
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
    data.tetherLength = 0.0f;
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
    switch (part) {
    case COSTUME_HEAD:
        sprintf(path, "%s%d/head/model", folder, costume);
        break;
    case COSTUME_BODY:
        sprintf(path, "%s%d/body/model", folder, costume);
        break;
    case COSTUME_LEGS:
        sprintf(path, "%s%d/legs/model", folder, costume);
        break;
    }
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
    switch (part) {
    case COSTUME_HEAD:
        sprintf(path, "%s%d/head/model", folder, costume);
        break;
    case COSTUME_BODY:
        sprintf(path, "%s%d/body/model", folder, costume);
        break;
    case COSTUME_LEGS:
        sprintf(path, "%s%d/legs/model", folder, costume);
        break;
    }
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
    data.tetherLength = 0.0f;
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
            state->ClearProgress(PROGRESS_SPECIAL_SET_STARTED);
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
        state->ClearProgress(PROGRESS_SPECIAL_SET_COMPLETED);
        AppMain::AddToolTip(text, -1, (AudioFX::ID)12);
    } else {
        AppMain::AddToolTip(GetLoc(502, Resource::GetLocale()), -1, (AudioFX::ID)45);
        AppMain::SetAdvertEvent(true);
    }
    state->CheckStickerCounts();
}
