#pragma once
/* The parts of the engine that the gameplay code uses. */
#include "Analytics.h"
#include "AsyncFile.h"
#include "Game.h"
#include "BufferObject.h"
#include "GenericMesh.h"
#include "Pak.h"
#include "SerialiseObject.h"
#include "Shaders.h"
#include "Texture.h"
#include "types.h"

class Player;
class SerialiseObject;
struct AnimData;
struct PlayerState;

/** Each mesh is drawn with the shader for its material, probably. */
const Shaders::ProgramName PROGRAM_OF_MESH = (Shaders::ProgramName)38;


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
}

void AudioBeginMusic(const char* path, bool loop);

namespace Particle {
class Manager {
public:
    int Add(u32 effect, const FVec3& position, const FVec3& velocity, int count);
};
}

/** The game's random number generator, a Mersenne Twister. */
namespace VeryRandom {
u32 Get();
void Initialise();
void InitMersenneTwister(u32 seed);

/** A random number from low to high. */
inline float GetRange(float low, float high) { return (float)(Get() & 0x7fff) * (1.0f / 32767.0f) * (high - low) + low; }
}

int GetEnableShadowMap();
u32 StringCrc32(const char* text);
const char* FindString(u32 hash);
void InitAnimClip(AnimData& data, const char* file);
int LoadAnimClip(AnimData& data, const char* path, AsyncFile::Priority priority);

const char* GetLoc(int stringId, int locale);

namespace Resource {
enum NotificationMessageType { NOTIFICATION_0, NOTIFICATION_STICKERS };
int GetLocale();
void SetupLocalNotification(NotificationMessageType type, int seconds, int value, bool on, const char* format, int value2);
int GetDevice();
Texture* LoadTexture(const char* path, bool unknown1, bool unknown2);
GenericModel* LoadModel(const char* path, bool unknown1, bool unknown2, bool offscreen, AsyncFile::Priority priority);
char* LoadFile(const char* path, const char* extension);
Pak::File* OpenFile(const char* path);
bool FacebookHasConnection();
}

class Parallax {
public:
    UNKNOWN(0x0, 0x44);
    Parallax(const char* theme, bool alternative);
    ~Parallax();
    void CheckInitTextures();
    void Render(const Matrix44& matrix, const FVec3& position, float, float, float, float);
};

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
    int triggersNeeded;  /* 0x278: how often the player has to do what a message asks */
    UNKNOWN(0x27c, 0x288);
    int unknown288;      /* 0x288 */

    virtual ~InGameTutorial();
    virtual void OnBeginEnter();
    void ResetTutorialValues();
    void SetState(InGameTutorialState state);
};
}

/** Parts of the camera and light, set for every frame. */
namespace AppMain {
void WhiteOut();
void SetShadowSize(float halfX, float halfY);
void SetLightDirection(const FVec3& direction, const FVec3& focus);
void SetCameraFocus(const FVec3& focus);
void SetCameraPos(const FVec3& position);
void SetCameraFov(float fovY);
int GetHeartsNeededToContinue();
void AddToolTip(const char* text, int icon, AudioFX::ID sound);
void SetAdvertEvent(bool on);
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
bool GetGodModeEnabled();
bool GetSpecialActive(int special);
Analytics* GetAnalytics();
void SetModelMatrix(const Matrix44& matrix, float scale);
void SetDefaultLights();
}
