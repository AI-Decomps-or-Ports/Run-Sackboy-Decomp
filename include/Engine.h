#pragma once
/* The parts of the engine that the gameplay code uses. */
#include "Analytics.h"
#include "AsyncFile.h"
#include "Game.h"
#include "BufferObject.h"
#include "Pak.h"
#include "SerialiseObject.h"
#include "Shaders.h"
#include "Texture.h"
#include "types.h"

class Player;
class SerialiseObject;
struct FrustumClip;
struct AnimData;
struct PlayerState;

/** Each mesh is drawn with the shader for its material, probably. */
const Shaders::ProgramName PROGRAM_OF_MESH = (Shaders::ProgramName)38;

namespace AsyncFile {
bool IsReady(int request);
char* GetData(int request);
u32 GetSize(int request);
void Release(int request);
void Cancel(int request);
}

namespace Resource {
int RequestFile(const char* path, const char* extension, AsyncFile::Priority priority);
Pak::File* OpenFile(const char* path);
}

class GenericMesh {
public:
    VertexBuffer* vertices;  /* 0x0 */
    IndexBuffer* indices;    /* 0x4 */
    char* unknown8;          /* 0x8 */
    UNKNOWN(0xc, 0x14);
    int frameCount;          /* 0x14 */
    void* unknown18[4];      /* 0x18, not owned */
    UNKNOWN(0x28, 0x288);
    std::string name;        /* 0x288, probably */
    UNKNOWN(0x28c, 0x290);
    int unknown290;          /* 0x290 */
    UNKNOWN(0x294, 0x298);
    u8 layer;                /* 0x298: which bit of a layer mask draws it */
    UNKNOWN(0x299, 0x2dc);
    Texture* texture;        /* 0x2dc */

    static int m_metricsIndexCount;
    static int m_metricsMeshCount;

    bool NameContains(const char* text);
    ~GenericMesh() {
        unknown18[0] = 0;
        unknown18[1] = 0;
        unknown18[2] = 0;
        unknown18[3] = 0;
        delete vertices;
        delete texture;
        delete indices;
        delete[] unknown8;
    }
};

class GenericModel {
public:
    bool pending;            /* 0x0: still loading in the background */
    UNKNOWN(0x1, 0xc);
    int request;             /* 0xc: AsyncFile request */
    GenericModel* previousPending;  /* 0x10 */
    GenericModel* nextPending;      /* 0x14 */
    u32 meshCount;           /* 0x18 */
    UNKNOWN(0x1c, 0x20);
    int textureCount;        /* 0x20 */
    UNKNOWN(0x24, 0x34);
    GenericMesh* meshes;     /* 0x34 */
    Texture** textures;      /* 0x38 */
    UNKNOWN(0x3c, 0x54);
    FVec3 boundsMin;         /* 0x54 */
    FVec3 boundsMax;         /* 0x60 */

    /** The models that are still loading. */
    static GenericModel* g_pFirstPending;

    ~GenericModel() {
        if (pending)
            AsyncFile::Cancel(request);
        pending = false;
        if (g_pFirstPending == this)
            g_pFirstPending = nextPending;
        if (previousPending)
            previousPending->nextPending = nextPending;
        if (nextPending)
            nextPending->previousPending = previousPending;
        previousPending = 0;
        nextPending = 0;
        delete[] meshes;
        if (textures) {
            for (int i = 0; i < textureCount; i++)
                delete textures[i];
            delete[] textures;
        }
    }

    /** Chooses the layer of every mesh that has a text in its name. */
    void SetLayer(const char* text, int layer) {
        for (int i = 0; i < (int)meshCount; i++) {
            GenericMesh& mesh = meshes[i];
            if (mesh.NameContains(text) == true)
                mesh.layer = layer;
        }
    }
    void RenderModelBlend(Shaders::ProgramName program, u32 flags, const FrustumClip* clip, int fromFrame, int toFrame,
                          float blend, u32 meshMask);
    void RenderModelBlend2Way(Shaders::ProgramName program, u32 flags, const FrustumClip* clip, int fromFrame, int toFrame,
                              float blend, int fromFrame2, int toFrame2, float blend2, float blendBetween, u32 meshMask);
};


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

namespace GameConfig {
void ProcessSerialiseObject(SerialiseObject* object, u32 kind);
}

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
int GetUpdateHandler();
Analytics* GetAnalytics();
void SetModelMatrix(const Matrix44& matrix, float scale);
void SetDefaultLights();
}
