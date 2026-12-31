/* The monster that chases the player. In the original this is a file of its own too: the rest of Player does not get
 * its functions inlined. */
#include <math.h>

#include "Engine.h"
#include "GameConfig.h"
#include "Player.h"
#include "World.h"

void Player::RestartNegativitron() {
    data.negativitronSpeed = negativitron.negSpeed;
    data.negativitronPosition.x = negativitron.startPosition;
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

/** The solid parts of him. In the intro sparks come from his hand while it is near the ground. */
void Player::RenderNegativitron() {
    if (data.negativitronState == NEGATIVITRON_INTRO)
        return;
    Matrix44 matrix;
    if (data.negativitronState == 1) {
        if (!AppMain::GetGame()->introScreenActive) {
            matrix = Matrix44::Identity();
            AppMain::SetModelMatrix(matrix, 0.05f);
            FVec3 hand = negativitronAnim.GetCurrentTrans(data.negativitronData, data.sparksBone) * 0.05f;
            if (hand.y < 0.15f)
                AppMain::GetGame()->world->AddSpark(5, hand);
        }
    } else {
        matrix = Matrix44::Translation(FVec3(data.negativitronPosition.x * AppMain::GetLogicalWidth() / 1136.0f,
                                             data.negativitronPosition.y + sackboy.halfHeight, negativitron.zDepth));
        Matrix44 rotation = Matrix44::RotationZ(data.unknown17f0 * (3.14159f / 180.0f));
        AppMain::SetModelMatrix(rotation * matrix, 0.05f);
    }
    negativitronAnim.Render(data.negativitronModel, data.negativitronData, 1, 0xffffffff);
}

/** The see-through parts of him. */
void Player::RenderAlphaNegativitron() {
    if (data.negativitronState == NEGATIVITRON_INTRO)
        return;
    Matrix44 matrix;
    if (data.negativitronState == 1) {
        matrix = Matrix44::Identity();
        AppMain::SetModelMatrix(matrix, 0.05f);
    } else {
        matrix = Matrix44::Translation(FVec3(data.negativitronPosition.x * AppMain::GetLogicalWidth() / 1136.0f,
                                             data.negativitronPosition.y + sackboy.halfHeight, negativitron.zDepth));
        Matrix44 rotation = Matrix44::RotationZ(data.unknown17f0 * (3.14159f / 180.0f));
        AppMain::SetModelMatrix(rotation * matrix, 0.05f);
    }
    negativitronAnim.Render(data.negativitronModel, data.negativitronData, 6, 0xffffffff);
}
