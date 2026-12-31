/* The monster that chases the player. In the original this is a file of its own too: the rest of Player does not get
 * its functions inlined. */
#include <math.h>

#include "Engine.h"
#include "GameConfig.h"
#include "Player.h"
#include "PlayerState.h"
#include "World.h"

void Player::RestartNegativitron() {
    data.negativitronSpeed = negativitron.negSpeed;
    data.negativitronPosition.x = negativitron.startPosition;
    data.negativitronAudioTime = 0.0f;
    data.negativitronGooTime = negativitron.gooTime;
    data.unknown17f0 = 0.0f;
    data.negativitronState = NEGATIVITRON_INTRO;
    data.roaring = false;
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
    if (data.negativitronVoice && data.negativitronVoiceEffect == data.negativitronVoice->effect)
        data.negativitronVoice->Stop();
    data.negativitronVoice = AudioFX::Play(sound, 1.0f, 1.0f, false, false);
    data.negativitronVoiceEffect = data.negativitronVoice ? data.negativitronVoice->effect : 0;
}

void Player::ResetNegativitron(bool reset) {
    data.negativitronState = NEGATIVITRON_OFF;
    if (reset == true) {
        if (data.negativitronVoice && data.negativitronVoiceEffect == data.negativitronVoice->effect) {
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
            data.roaring = true;
        }
    }
}

/** From now on nobody explains any more how to shake him off. */
static inline void SetNegativitronSeen() {
    if (!(AppMain::GetPlayerState()->purchases & PURCHASE_NEGATIVITRON_SEEN)) {
        AppMain::GetPlayerState()->purchases |= PURCHASE_NEGATIVITRON_SEEN;
        AppMain::GetPlayerState()->dirty = true;
    }
}

/** Sackboy got away from him. */
static inline void CountEscape() {
    AppMain::GetGame()->AddStat(52, 1);
    if ((u32)AppMain::GetPlayerState()->stats[52] >= 25) {
        PlayerState* state = AppMain::GetPlayerState();
        if (!(state->flags & FLAG_ESCAPED_25_TIMES)) {
            state->flags |= FLAG_ESCAPED_25_TIMES;
            state->dirty = true;
            state->SaveState();
        }
    }
}

/** What the monster does. It comes when Sackboy is in goo and has nothing that protects him. A dash, a pickup or the
 *  shield drives it away; gliding only leaves it behind for a while. */
void Player::UpdateNegativitron(float deltaTime) {
    bool dying = false;
    if (data.unknownE0a || data.deathTicks != 0)
        dying = true;
    if (data.negativitronLoop) {
        switch (data.negativitronState) {
        case NEGATIVITRON_INTRO:
        case NEGATIVITRON_GAME_START:
        case NEGATIVITRON_COMING:
        case NEGATIVITRON_OFF:
            data.negativitronLoop->SetGain(0.0f);
            break;
        default:
            data.negativitronLoop->SetGain((1.0f - data.negativitronPosition.x / negativitron.startPosition) * 1.2f);
            break;
        }
    }
    switch (data.negativitronState) {
    case NEGATIVITRON_INTRO:
        if (AppMain::GetGame()->gameStart) {
            negativitronAnim.SetClip(70, false);
            data.negativitronState = NEGATIVITRON_GAME_START;
        } else {
            data.suckTime = negativitron.deathTime;
            data.negativitronPosition.x = negativitron.startPosition;
            if (!dying) {
                if (data.inGoo) {
                    if (data.dashTicks == 0 && data.pickupCount == 0 && !(data.shieldTime > 0.0f)) {
                        data.negativitronState = NEGATIVITRON_COMING;
                        data.negativitronGooTime = negativitron.gooTime;
                        PlayNegativatronAudio((AudioFX::ID)70);
                    }
                } else {
                    data.negativitronPosition.y = data.position.y;
                }
            }
        }
        break;
    case NEGATIVITRON_GAME_START:
        if (!AppMain::GetGame()->gameStart) {
            if (!AppMain::GetGame()->HasHeadStartToUse())
                data.negativitronState = NEGATIVITRON_INTRO;
        }
        break;
    case NEGATIVITRON_COMING:
        if (dying == true) {
            data.negativitronState = NEGATIVITRON_OFF;
        } else {
            negativitronAnim.SetClip(ANIM_CLIP_NEGATIVITRON_IDLE, false);
            data.negativitronPosition.x += negativitron.introTime * deltaTime;
            data.negativitronPosition.y = data.position.y;
            if (data.negativitronPosition.x >= negativitron.endPosition)
                data.negativitronState = NEGATIVITRON_CHASING;
        }
        break;
    case NEGATIVITRON_CHASING: {
        if (data.roaring) {
            if (negativitronAnim.finished)
                data.roaring = false;
        } else {
            negativitronAnim.SetClip(72, false);
        }
        if (dying == true) {
            data.negativitronState = NEGATIVITRON_OFF;
            break;
        }
        if (!(AppMain::GetPlayerState()->purchases & PURCHASE_NEGATIVITRON_SEEN))
            data.world->RenderNegitivitronTutorial(deltaTime);
        if (data.negativitronGooTime > 0.0f)
            data.negativitronGooTime -= deltaTime;
        if (data.inGoo && data.negativitronGooTime > 0.0f)
            data.negativitronPosition.x += negativitron.negSpeed * deltaTime * negativitron.gooRate;
        else
            data.negativitronPosition.x += negativitron.negSpeed * deltaTime;
        NegativitronRandomRoar(deltaTime);
        if (data.negativitronPosition.x >= negativitron.deathDistance) {
            data.negativitronState = NEGATIVITRON_SUCKING;
            PlayNegativatronAudio((AudioFX::ID)76);
            negativitronAnim.SetClip(77, false);
        }
        if (data.dashTicks != 0) {
            VeryRandom::Get();
            PlayNegativatronAudio((AudioFX::ID)75);
            data.negativitronState = NEGATIVITRON_OFF;
            SetNegativitronSeen();
            negativitronAnim.SetClip(76, false);
            if (data.world->tutorialActive & !AppMain::GetCreditsActive())
                data.world->TutorialTrigger();
            break;
        }
        if (data.gliding) {
            data.negativitronPosition.x -= data.velocity.x * deltaTime * negativitron.glideMultiplier;
            if (data.negativitronPosition.x < negativitron.startPosition)
                data.negativitronPosition.x = negativitron.startPosition;
            data.negativitronPosition.y += (data.position.y - data.negativitronPosition.y) * negativitron.normalYLerp;
        } else {
            data.negativitronPosition.y += (data.position.y - data.negativitronPosition.y) * negativitron.fastYLerp;
        }
        if (data.unknownE0a || data.deathTicks != 0)
            data.negativitronState = NEGATIVITRON_OFF;
        if ((data.pickupCount != 0 || data.shieldTime > 0.0f) && !data.gliding) {
            VeryRandom::Get();
            PlayNegativatronAudio((AudioFX::ID)75);
            data.negativitronState = NEGATIVITRON_OFF;
            SetNegativitronSeen();
            negativitronAnim.SetClip(76, false);
        }
        break;
    }
    case NEGATIVITRON_SUCKING:
        // Faster and faster towards Sackboy.
        data.negativitronPosition.x += (1.0 - data.suckTime / negativitron.deathTime) * deltaTime *
                                       (-negativitron.deathDistance - negativitron.deathPoint);
        negativitronAnim.SetClip(77, false);
        if (dying == true)
            data.negativitronState = NEGATIVITRON_OFF;
        data.suckTime -= deltaTime;
        data.negativitronPosition.y += (data.position.y - data.negativitronPosition.y) * negativitron.fastYLerp;
        if (data.dashTicks != 0 || data.gliding || data.pickupCount != 0 || data.shieldTime > 0.0f) {
            data.suckTime = negativitron.deathTime;
            data.negativitronState = NEGATIVITRON_CHASING;
            if (data.dashTicks != 0 || data.shieldTime > 0.0f)
                CountEscape();
        }
        if (!(AppMain::GetPlayerState()->purchases & PURCHASE_NEGATIVITRON_SEEN))
            data.world->RenderNegitivitronTutorial(deltaTime);
        if (data.negativitronPosition.x >= negativitron.deathPoint)
            data.negativitronState = NEGATIVITRON_CATCHING;
        if (data.unknownE0a || data.deathTicks != 0) {
            PlayNegativatronAudio((AudioFX::ID)70);
            data.negativitronState = NEGATIVITRON_OFF;
            negativitronAnim.SetClip(76, false);
        }
        break;
    case NEGATIVITRON_OFF:
        negativitronAnim.SetClip(76, false);
        data.negativitronPosition.x += negativitron.startPosition * deltaTime * negativitron.resetSpeed;
        if (data.negativitronPosition.x <= negativitron.startPosition)
            data.negativitronState = NEGATIVITRON_INTRO;
        break;
    case NEGATIVITRON_CATCHING:
        negativitronAnim.SetClip(74, false);
        DeadlyTouch(DEATH_NEGATIVITRON);
        PlayNegativatronAudio((AudioFX::ID)69);
        data.negativitronState = NEGATIVITRON_CAUGHT;
        break;
    case NEGATIVITRON_CAUGHT:
        if (data.deathTicks == 0) {
            data.negativitronState = NEGATIVITRON_OFF;
            if (AppMain::GetPlayerState()->purchases & PURCHASE_NEGATIVITRON_SEEN) {
                AppMain::GetPlayerState()->purchases -= PURCHASE_NEGATIVITRON_SEEN;
                AppMain::GetPlayerState()->dirty = true;
            }
        }
        if (data.shieldTime > 0.0f) {
            CountEscape();
            VeryRandom::Get();
            PlayNegativatronAudio((AudioFX::ID)75);
            data.negativitronState = NEGATIVITRON_OFF;
            negativitronAnim.SetClip(76, false);
            SetNegativitronSeen();
        }
        break;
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
