#pragma once
#include <SLES/OpenSLES.h>

#include "types.h"

/** A sound in memory, from a WAV file. */
class AudioEffect {
public:
    float minDistance;       /* 0x0, probably; not used by this platform */
    float maxDistance;       /* 0x4, probably; not used by this platform */
    void* samples;           /* 0x8 */
    u32 sampleRate;          /* 0xc */
    u32 size;                /* 0x10 */
    AudioEffect* previous;   /* 0x14 */
    AudioEffect* next;       /* 0x18 */

    AudioEffect(void* wav, u32 wavSize);
    ~AudioEffect();
    bool IsValid() const;
    u32 GetBuffer() const;
};

/** Plays one sound at a time. */
class AudioSource {
public:
    SLObjectItf player;            /* 0x0 */
    SLBufferQueueItf bufferQueue;  /* 0x4 */
    SLPlayItf play;                /* 0x8 */
    SLVolumeItf volume;            /* 0xc */
    SLPlaybackRateItf playbackRate;  /* 0x10 */
    SLmillibel maxVolume;          /* 0x14, hundredths of a decibel */
    bool playing;                  /* 0x16 */
    SLpermille minRate, maxRate, rateStep;  /* 0x18 */
    const AudioEffect* effect;     /* 0x20 */
    FVec3 position;                /* 0x24 */
    FVec3 velocity;                /* 0x30 */
    float pitch;                   /* 0x3c */
    float gain;                    /* 0x40 */
    float duck;                    /* 0x44 */
    bool loop;                     /* 0x48 */
    bool highPriority;             /* 0x49: may not be cut off for another sound */
    bool started;                  /* 0x4a */
    bool canPause;                 /* 0x4b */

    AudioSource() {
        Init();
        position = FVec3(0, 0, 0);
    }
    ~AudioSource();
    void Init();
    void SetPosition(const FVec3& value);
    void SetVelocity(const FVec3& value);
    void SetHighPriority(bool value);
    void SetLoop(bool value);
    void SetCanPause(bool value);
    void SetPitch(float value);
    void Mute();
    void Unmute();
    void SetGain(float value);
    float GetGain();
    void SetDuck(float value);
    bool IsPlaying();
    void BufferFinished(SLBufferQueueItf queue);
    void SetPlaying();
    bool IsPaused();
    bool Resume();
    bool Play();
    bool Stop();
    bool Pause();
    bool SetEffect(const AudioEffect* newEffect);
    void SetAttenuation(float minDistance, float maxDistance);
};

/** Where the player hears from. */
class AudioListener {
public:
    FVec3 position;          /* 0x0 */
    FVec3 velocity;          /* 0xc */
    FVec3 forward;           /* 0x18 */
    FVec3 up;                /* 0x24 */
    float gain;              /* 0x30, the main volume */

    AudioListener(const FVec3& startPosition);
    ~AudioListener();
    bool Apply();
    void SetOrient(const FVec3& newPosition, const FVec3& newForward, const FVec3& newUp);
    void SetGain(float value);
    float GetGain();
    void SetVelocity(const FVec3& value);
};

class AudioManager {
public:
    static AudioManager g_audioManager;

    AudioSource* sources[30];  /* 0x0 */
    AudioEffect* effects;      /* 0x78, a linked list */
    AudioListener* listener;   /* 0x7c */
    u32 nextSource;            /* 0x80 */
    u32 sourceCount;           /* 0x84 */

    AudioManager();
    ~AudioManager();
    void Release();
    void Init();
    void SetMasterGain(float gain);
    void RestoreContext();
    void ClearContext();
    AudioEffect* CreateEffect(void* wav, u32 wavSize);
    bool ReleaseEffect(AudioEffect* effect);
    u32 FreeSlot();
    AudioSource* PlayAttenuation(AudioEffect* effect, float gain, float pitch, float minDistance, float maxDistance,
                                 bool loop, const FVec3* position);
    void Pause();
    void Resume();
    void DuckSources(AudioSource* except, float duck);
    AudioSource* Play(AudioEffect* effect, float gain, float pitch, bool loop, const FVec3* position,
                      bool highPriority);
    float GetMasterGain();
    void SetListener(const Matrix44& camera);
    void SetListenerVelocity(const FVec3& velocity);
    void Stop();
};

int CheckALError();
bool AudioBeginMusic(const char* path, bool loop);
bool AudioStopMusic();
bool AudioPauseMusic();
bool AudioResumeMusic();
bool AudioRestartMusic();
bool AudioSetMusicVolume(float volume);
