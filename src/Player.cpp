#include "Player.h"
#include "GameConfig.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Engine.h"
#include "PlayerState.h"
#include "Prefab.h"
#include "Stickers.h"
#include "World.h"

CostumeData Player::m_costumeData[COSTUME_PART_COUNT];
CostumeData Player::m_costumeDataAsync[COSTUME_PART_COUNT];
GenericModel* Player::m_pModelPickup[4];

/** Stops the loading of a part of the costume. */
void Player::CancelCostumePartAsync(CostumePart part) {
    if (m_costumeDataAsync[part].request != -1)
        AsyncFile::Cancel(m_costumeDataAsync[part].request);
    if (m_costumeDataAsync[part].model) {
        delete m_costumeDataAsync[part].model;
        m_costumeDataAsync[part].model = 0;
    }
    m_costumeDataAsync[part].Clear();
}

void Player::DeleteCostume() {
    for (int i = 0; i < COSTUME_PART_COUNT; i++) {
        if (m_costumeData[i].model) {
            delete m_costumeData[i].model;
            m_costumeData[i].model = 0;
        }
        m_costumeData[i].Clear();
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

void Player::RestartNegativitron() {
    data.negativitronSpeed = negativitron.negSpeed;
    data.negativitronX = negativitron.startPosition;
    data.negativitronAudioTime = 0.0f;
    data.negativitronGooTime = negativitron.gooTime;
    data.unknown17f0 = 0.0f;
    data.negativitronState = NEGATIVITRON_INTRO;
    data.unknown17f4 = false;
    data.unknown17f8 = 1.0f;
    data.world->ResetNegitivitronTutorial();
    negativitronAnim.from.clip = ANIM_CLIP_NEGATIVITRON_IDLE;
    negativitronAnim.to.clip = ANIM_CLIP_NEGATIVITRON_IDLE;
    if (data.negativitronLoop) {
        data.negativitronLoop->Stop();
        data.negativitronLoop = 0;
    }
    data.negativitronLoop = AudioFX::Play((AudioFX::ID)77, 1.0f, 0.0f, true, false);
}

void Player::InitialiseNegativitron() {
    negativitron.SerialiseIn("Config/Negativitron.txt");
    GameConfig::ProcessSerialiseObject(&negativitron, CONFIG_KEY_NEGATIVITRON);
    data.negativitronModel = Resource::LoadModel("Models/Negativitron/gameplay/costume0/body/model", false, true,
                                                 AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    LoadAnimClip(data.negativitronData, "Models/Negativitron/gameplay/costume0/body/model", AsyncFile::PRIORITY_0);
    data.sparksBone = data.negativitronData.FindBone(StringCrc32("trSkel_body_sparksR"));
    negativitronAnim.SetSubFrames(3);
    data.negativitronLoop = 0;
    RestartNegativitron();
}

/** Stops its voice, and plays another sound. */
void Player::PlayNegativatronAudio(AudioFX::ID sound) {
    if (data.negativitronVoice && data.negativitronVoiceId == data.negativitronVoice->playId)
        data.negativitronVoice->Stop();
    data.negativitronVoice = AudioFX::Play(sound, 1.0f, 1.0f, false, false);
    data.negativitronVoiceId = data.negativitronVoice ? data.negativitronVoice->playId : 0;
}

void Player::ResetNegativitron(bool reset) {
    data.negativitronState = NEGATIVITRON_OFF;
    if (reset == true) {
        if (data.negativitronVoice && data.negativitronVoiceId == data.negativitronVoice->playId) {
            data.negativitronVoice->Stop();
            data.negativitronVoice = 0;
        }
    }
}

int Player::GetNegState() { return data.negativitronState; }

/** Every few seconds there is a chance that it roars. */
void Player::NegativitronRandomRoar(float deltaTime) {
    data.negativitronAudioTime += deltaTime;
    if (data.negativitronAudioTime > negativitron.audioTime) {
        data.negativitronAudioTime = 0.0f;
        if (VeryRandom::Get() % 100 < (u32)negativitron.audioChance) {
            PlayNegativatronAudio((AudioFX::ID)(70 + (VeryRandom::Get() & 3)));
            negativitronAnim.SetClip(ANIM_CLIP_NEGATIVITRON_ROAR, false);
            data.unknown17f4 = true;
        }
    }
}

/** A new bubble hangs on the string: takes the old one away. */
void Player::CollectFreebie() {
    if (data.tetherTexture) {
        delete data.tetherTexture;
        data.tetherTexture = 0;
    }
    data.tetherTexture = 0;
    data.tetherPropState = -2;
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
    data.fairyPosition = data.position + FVec2(data.fairyOffsetX, data.fairyOffsetY);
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
    data.unknownE50 = false;
    data.unknownE4c = 0;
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
        angle -= pad->bounceAngle * (3.14159265f / 180.0f);
    FVec2 along = Rotate(FVec2(1.0f, 0.0f), prop->rotation);
    FVec2 up = Rotate(FVec2(0.0f, 1.0f), prop->rotation);
    if (snap) {
        data.velocity = FVec2(0.0f, 0.0f);
        FVec3 center = prop->GetPosWorldSpace();
        data.position.y = center.y + up.y * sackboy.halfHeight;
        data.world->nudge += center.x + up.x * sackboy.halfHeight - data.position.x;
        up = Rotate(FVec2(0.0f, 1.0f), angle);
    } else {
        data.velocity.x *= fabsf(along.x);
        data.velocity.y *= fabsf(along.y);
    }
    data.velocity.x += up.x * pad->bounceSpeed;
    data.velocity.y += up.y * pad->bounceSpeed;
    data.unknownE08 = true;
    data.unknownE0d = false;
    data.unknownE0e = false;
    data.unknownE09 = false;
    data.dashTicks = 0;
    data.jumpClip = 26;
    if (!(VeryRandom::Get() & 1))
        data.jumpClip = (VeryRandom::Get() & 1) ? 29 : 28;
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
    data.tetherLength = 0.0f;
    data.tetherProp = 312;
    data.tetherPropState = sticker;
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
