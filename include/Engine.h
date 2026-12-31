#pragma once
/* The parts of the engine that the gameplay code uses. */
#include "Analytics.h"
#include "AsyncFile.h"
#include "BufferObject.h"
#include "Game.h"
#include "GenericMesh.h"
#include "Pak.h"
#include "Resource.h"
#include "Parallax.h"
#include "Particle.h"
#include "SerialiseObject.h"
#include "Shaders.h"
#include "Texture.h"
#include "types.h"

class Player;
class Prop;
class SerialiseObject;
struct AnimData;
struct PlayerState;

namespace Resource {
int RequestFile(const char* path, const char* extension, AsyncFile::Priority priority);
Pak::File* OpenFile(const char* path);
}

class AudioSource {
public:
    UNKNOWN(0x0, 0x20);
    u32 playId;          /* 0x20: differs for every sound played, so that a finished one is not mistaken for a new one */

    void Stop();
    void SetGain(float gain);
    void SetPitch(float pitch);
    bool IsPlaying();
};

/** The sounds, by number. Named after where they are used. */
namespace AudioFX {
AudioSource* Play(ID sound, float gain, float pitch, bool loop, bool unknown);
void Load(ID group);
void Release(ID group);
}

void AudioBeginMusic(const char* path, bool loop);

/** The game's random number generator, a Mersenne Twister. */
namespace VeryRandom {
u32 Get();
void Initialise();
void InitMersenneTwister(u32 seed);

/** A random number from low to high. */
inline float GetRange(float low, float high) { return (float)(Get() & 0x7fff) * (1.0f / 32767.0f) * (high - low) + low; }
}

u32 StringCrc32(const char* text);
int FindString(u32 hash);
void InitAnimClip(AnimData& data, const char* file);
int LoadAnimClip(AnimData& data, const char* path, AsyncFile::Priority priority);

const char* GetLoc(int stringId, int locale);

namespace Resource {
int GetLocale();
int GetDevice();
int GetScreenWidth();
int GetScreenHeight();
Texture* LoadTexture(const char* path, bool unknown1, bool unknown2);
GenericModel* LoadModel(const char* name, bool plainTexture, bool bumpMapped, bool alwaysReflect, AsyncFile::Priority priority);
char* LoadFile(const char* path, const char* extension);
Pak::File* OpenFile(const char* path);
bool FacebookHasConnection();
}

/* MenuInGameTutorial.h has the real page. */
#ifndef MENU_REAL_TUTORIAL
namespace Menu {
enum InGameTutorialState { TUTORIAL_STATE_0 };
/** The messages of the tutorial. */
class InGameTutorial {
public:
    UNKNOWN(0x4, 0x21c);
    int state;           /* 0x21c */
    UNKNOWN(0x220, 0x250);
    int unknown250;      /* 0x250 */
    UNKNOWN(0x254, 0x278);
    /* How often the player has to do what a message asks: in general, tap to jump, hold to jump, spikes, trundle, dash. */
    int tickNum[6];      /* 0x278 */

    virtual ~InGameTutorial();
    virtual void OnBeginEnter();
    void ResetTutorialValues();
    void SetState(InGameTutorialState state);
};
}
#endif

/** Parts of the camera and light, set for every frame. */
namespace AppMain {
void WhiteOut();
void SetGameStart(bool start);
bool GetMaxSpeed();
bool GetHalfSpeed();
bool GetBoostUp();
bool GetReversed();
bool GetTutorialDashAllowed();
bool TransitionFinished();
void DisableIAPChecking();
bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowRear);
FVec2 TouchGetDragDelta(bool allowRear);
void SetShadowSize(float halfX, float halfY);
void SetLightDirection(const FVec3& direction, const FVec3& focus);
void SetCameraFocus(const FVec3& focus);
void SetCameraUp(const FVec3& up);
void SetCameraPos(const FVec3& position);
void SetCameraFov(float fovY);
int GetHeartsNeededToContinue();
void AddToolTip(const char* text, int icon, AudioFX::ID sound);
void SetAdvertEvent(bool on);
float GetPickupProbBubble(float x);
float GetGoodyProbBubble();
float GetUpgradeProbBubble();
void SetPickupLastPosX(float x);
bool PropExistsInQueue(int type, bool visibleOnly);
void SetInitialStickerPropIndex(int index);
void SetCreditsScoreboard(Prop* scoreboard);
void SetLatestSpecialStickerGroupCollected(int group);
void SetLatestSpecialStickerGroupCompleted(int group);
Game* GetGame();
PlayerState* GetPlayerState();
Player* GetPlayer();
Particle::Manager* GetParticleSystem();
bool GetPaused();
bool GetEnableOffscreenRender();
bool GetCreditsActive();
bool GetTutorialActive();
bool GetGameRunning();
float GetLogicalWidth();
float GetLogicalHeight();
bool GetGodModeEnabled();
bool GetSpecialActive(int special);
Analytics* GetAnalytics();
void SetModelMatrix(const Matrix44& matrix, float scale);
void SetDefaultLights();
void SetReflectParams();
bool GetShadowPass();
ParamTable* GetParamTable();
}
