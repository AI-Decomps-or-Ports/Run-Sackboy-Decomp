#pragma once
/* The parts of the engine that the gameplay code uses. */
#include "AsyncFile.h"
#include "Game.h"
#include "Pak.h"
#include "types.h"

class Player;
class SerialiseObject;
struct FrustumClip;
struct AnimData;
struct PlayerState;
namespace Shaders { enum ProgramName { PROGRAM_TILE = 31, PROGRAM_MODEL_BLEND = 38 }; }

class Texture {
public:
    UNKNOWN(0x0, 0x10);
    u32 handle;          /* 0x10, probably the OpenGL name */
    u32 unknown14;       /* 0x14, probably that of a second one */

    ~Texture();
    void SetWrapU(bool repeat);
    void SetWrapV(bool repeat);
    bool IsLoaded() const { return handle || unknown14; }
};

struct GenericMesh {
    UNKNOWN(0x0, 0x14);
    int frameCount;      /* 0x14 */
    UNKNOWN(0x18, 0xb8);
};

class GenericModel {
public:
    bool pending;        /* 0x0: still loading in the background */
    UNKNOWN(0x1, 0x18);
    u32 meshCount;       /* 0x18 */
    UNKNOWN(0x1c, 0x20);
    int textureCount;    /* 0x20 */
    UNKNOWN(0x24, 0x34);
    GenericMesh* meshes; /* 0x34 */
    Texture** textures;  /* 0x38 */

    ~GenericModel();
    void RenderModelBlend(Shaders::ProgramName program, u32 flags, const FrustumClip* clip, int fromFrame, int toFrame,
                          float blend, u32 meshMask);
    void RenderModelBlend2Way(Shaders::ProgramName program, u32 flags, const FrustumClip* clip, int fromFrame, int toFrame,
                              float blend, int fromFrame2, int toFrame2, float blend2, float blendBetween, u32 meshMask);
};

namespace AsyncFile {
bool IsReady(int request);
char* GetData(int request);
u32 GetSize(int request);
void Release(int request);
void Cancel(int request);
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

/** A sound that is still ours only while the source has not been given to another sound. */
struct AudioHandle {
    AudioSource* source;
    u32 playId;

    void Stop() {
        if (source) {
            if (source->playId == playId)
                source->Stop();
            source = 0;
        }
    }
};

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

u32 StringCrc32(const char* text);
const char* FindString(u32 hash);
void LoadAnimClip(AnimData& data, const char* path, AsyncFile::Priority priority);

namespace Resource {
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

namespace GameConfig {
void ProcessSerialiseObject(SerialiseObject* object, u32 kind);
}

namespace Menu {
enum InGameTutorialState { TUTORIAL_STATE_0 };
/** The messages of the tutorial. */
class InGameTutorial {
public:
    UNKNOWN(0x0, 0x21c);
    int state;           /* 0x21c */
    UNKNOWN(0x220, 0x250);
    int unknown250;      /* 0x250 */
    UNKNOWN(0x254, 0x278);
    int triggersNeeded;  /* 0x278: how often the player has to do what a message asks */
    UNKNOWN(0x27c, 0x288);
    int unknown288;      /* 0x288 */

    void ResetTutorialValues();
    void SetState(InGameTutorialState state);
};
}

namespace AppMain {
void SetCameraFocus(const FVec3& focus);
void SetCameraPos(const FVec3& position);
void SetCameraFov(float fovY);
int GetHeartsNeededToContinue();
Game* GetGame();
PlayerState* GetPlayerState();
Player* GetPlayer();
Particle::Manager* GetParticleSystem();
bool GetPaused();
bool GetEnableOffscreenRender();
bool GetCreditsActive();
bool GetTutorialActive();
bool GetGameRunning();
void SetModelMatrix(const Matrix44& matrix, float scale);
}
