/* The monster that chases the player. In the original this is a file of its own too: the rest of Player does not get
 * its functions inlined. */
#include <math.h>

#include "Engine.h"
#include "Player.h"
#include "World.h"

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
