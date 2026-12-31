#include "Player.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Engine.h"
#include "PlayerState.h"
#include "Prefab.h"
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
    data.shieldTime = AppMain::GetGame()->shieldTimeHeart;
    AudioFX::Play((AudioFX::ID)10, 1.0f, 1.0f, false, false);
    data.autoShieldState = 2;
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
    GameConfig::ProcessSerialiseObject(&negativitron, 4);
    data.negativitronModel = Resource::LoadModel("Models/Negativitron/gameplay/costume0/body/model", false, true,
                                                 AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    LoadAnimClip(data.negativitronData, "Models/Negativitron/gameplay/costume0/body/model", AsyncFile::PRIORITY_0);
    data.sparksBone = data.negativitronData.FindBone(StringCrc32("trSkel_body_sparksR"));
    negativitronAnim.subFrameScale = 0.125f;
    negativitronAnim.subFrameShift = 3;
    negativitronAnim.subFrameMask = 7;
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
    if (data.tetherModel) {
        delete data.tetherModel;
        data.tetherModel = 0;
    }
    data.tetherLength = 0.0f;
    data.tetherProp = 313;
    data.tetherPropModel = -2;
    data.tetherModel = 0;
    PlayerState* state = AppMain::GetPlayerState();
    state->CountStat(51, 1);
    state->freebieCollected = true;
}
