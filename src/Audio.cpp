#include "Audio.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

bool engine_PlayMusic(const char* path, bool loop);
void engine_StopMusic();
void engine_PauseMusic();
void engine_ResumeMusic();
void engine_RestartMusic();
void engine_SetMusicVolume(float volume);

AudioManager AudioManager::g_audioManager;
bool g_bMusicMuted;
char currentTrackResource[32];

static SLObjectItf outputMix;
static SLEngineItf engine;
static SLObjectItf engineObject;

/** The assert of the original. Its line numbers are part of the library, so they are given here. */
#define ASSERT_SUCCESS(result, line)                                                            \
    if ((result) != SL_RESULT_SUCCESS)                                                          \
        __assert2("Code/Platform/android/Audio.cpp", line, __PRETTY_FUNCTION__, "SL_RESULT_SUCCESS == result")

/** Left over from a platform with OpenAL. */
int CheckALError() { return 0; }

/** The parts of a WAV file. */
struct WavHeader {
    char riff[4];
    u32 riffSize;
    char wave[4];
    char fmt[4];
    u32 formatSize;          /* 0x10 */
    u16 format, channels;
    u32 sampleRate;          /* 0x18 */
};

struct WavChunk {
    char id[4];
    u32 size;
    char data[1];
};

/** ORIGINAL BEHAVIOR: reads past the end of a file without a "data" chunk; the size is not checked. */
AudioEffect::AudioEffect(void* wav, u32 wavSize) : minDistance(10.0f), maxDistance(100.0f), previous(0), next(0) {
    WavHeader* header = (WavHeader*)wav;
    u32 offset = header->formatSize + 20;
    char* chunk = (char*)wav + 36;
    if (offset != 36)
        chunk = (char*)wav + offset;
    sampleRate = header->sampleRate;
    while (true) {
        if (chunk[0] == 'd' && chunk[1] == 'a' && chunk[2] == 't' && chunk[3] == 'a') {
            size = ((WavChunk*)chunk)->size;
            samples = malloc(size);
            memcpy(samples, chunk + 8, size);
            break;
        }
        chunk += ((WavChunk*)chunk)->size + 8;
    }
}

AudioEffect::~AudioEffect() {
    if (samples) {
        free(samples);
        samples = 0;
    }
}

bool AudioEffect::IsValid() const { return true; }

/** Left over from a platform with OpenAL. */
u32 AudioEffect::GetBuffer() const { return 0; }

/** ORIGINAL BEHAVIOR: highPriority keeps its value. */
void AudioSource::Init() {
    play = 0;
    player = 0;
    effect = 0;
    velocity = FVec3(0, 0, 0);
    pitch = 1.0f;
    gain = 1.0f;
    duck = 1.0f;
    canPause = true;
    playing = false;
    started = false;
    loop = false;
}

void AudioSource::SetPosition(const FVec3& value) { position = value; }
void AudioSource::SetVelocity(const FVec3& value) { velocity = value; }
void AudioSource::SetHighPriority(bool value) { highPriority = value; }
void AudioSource::SetLoop(bool value) { loop = value; }
void AudioSource::SetCanPause(bool value) { canPause = value; }
void AudioSource::SetPitch(float value) { pitch = value; }
void AudioSource::Mute() { (*volume)->SetMute(volume, SL_BOOLEAN_TRUE); }

/** ORIGINAL BEHAVIOR: mutes as well. */
void AudioSource::Unmute() { (*volume)->SetMute(volume, SL_BOOLEAN_TRUE); }

void AudioSource::SetGain(float value) {
    if (value < 0.0f)
        value = 0.0f;
    if (value > 1.0f)
        value = 1.0f;
    if (gain != value) {
        gain = value;
        SLmillibel level = SL_MILLIBEL_MIN;
        if (value > 0.00001) {
            SLmillibel decibels = log10f(value) * 20.0f;
            level = decibels * 100;
            if (level > maxVolume)
                level = maxVolume;
        }
        if (volume)
            (*volume)->SetVolumeLevel(volume, level);
    }
}

float AudioSource::GetGain() { return gain; }

/** ORIGINAL BEHAVIOR: the new value is only compared; the volume is set from the old one, which never changes. */
void AudioSource::SetDuck(float value) {
    if (duck != value) {
        SLmillibel level = duck * gain * (maxVolume - SL_MILLIBEL_MIN) + SL_MILLIBEL_MIN;
        (*volume)->SetVolumeLevel(volume, level);
    }
}

AudioSource::~AudioSource() {
    if (player) {
        (*player)->Destroy(player);
        player = 0;
    }
}

bool AudioSource::IsPlaying() { return started || playing; }

/** The end of the sound was reached. */
void bqPlayerCallback(SLBufferQueueItf queue, void* context) { ((AudioSource*)context)->BufferFinished(queue); }

void AudioSource::BufferFinished(SLBufferQueueItf queue) {
    if (loop) {
        (*queue)->Enqueue(queue, effect->samples, effect->size);
    } else {
        (*play)->SetPlayState(play, SL_PLAYSTATE_STOPPED);
        playing = false;
        started = false;
    }
}

void AudioSource::SetPlaying() { playing = true; }

bool AudioSource::IsPaused() {
    SLuint32 state;
    (*play)->GetPlayState(play, &state);
    return state == SL_PLAYSTATE_PAUSED;
}

bool AudioSource::Resume() {
    (*play)->SetPlayState(play, SL_PLAYSTATE_PLAYING);
    return true;
}

bool AudioSource::Play() {
    if ((*bufferQueue)->Enqueue(bufferQueue, effect->samples, effect->size) != SL_RESULT_SUCCESS)
        return false;
    (*bufferQueue)->RegisterCallback(bufferQueue, bqPlayerCallback, this);
    SLpermille rate = (int)(pitch * 1000.0f);
    if (rate < minRate)
        rate = minRate;
    if (rate > maxRate)
        rate = maxRate;
    (*playbackRate)->SetRate(playbackRate, rate);
    (*play)->SetPlayState(play, SL_PLAYSTATE_PLAYING);
    started = true;
    return true;
}

bool AudioSource::Stop() {
    if (play)
        (*play)->SetPlayState(play, SL_PLAYSTATE_STOPPED);
    if (player) {
        (*player)->Destroy(player);
        player = 0;
    }
    Init();
    return true;
}

bool AudioSource::Pause() {
    if (!canPause)
        return false;
    (*play)->SetPlayState(play, SL_PLAYSTATE_PAUSED);
    return true;
}

/** Makes a player for the sound. False if that fails. */
bool AudioSource::SetEffect(const AudioEffect* newEffect) {
    effect = newEffect;
    if (!newEffect)
        return true;

    SLDataLocator_BufferQueue queueLocator = {SL_DATALOCATOR_BUFFERQUEUE, 1};
    SLDataFormat_PCM format = {SL_DATAFORMAT_PCM, 1, newEffect->sampleRate * 1000, SL_PCMSAMPLEFORMAT_FIXED_16,
                               SL_PCMSAMPLEFORMAT_FIXED_16, SL_SPEAKER_FRONT_CENTER, SL_BYTEORDER_LITTLEENDIAN};
    SLDataSource source = {&queueLocator, &format};
    SLDataLocator_OutputMix mixLocator = {SL_DATALOCATOR_OUTPUTMIX, outputMix};
    SLDataSink sink = {&mixLocator, 0};
    const SLInterfaceID interfaces[4] = {SL_IID_BUFFERQUEUE, SL_IID_EFFECTSEND, SL_IID_VOLUME, SL_IID_PLAYBACKRATE};
    const SLboolean required[4] = {SL_BOOLEAN_TRUE, SL_BOOLEAN_TRUE, SL_BOOLEAN_TRUE, SL_BOOLEAN_TRUE};
    SLresult result = (*engine)->CreateAudioPlayer(engine, &player, &source, &sink, 4, interfaces, required);
    result |= (*player)->Realize(player, SL_BOOLEAN_FALSE);
    if (result == SL_RESULT_SUCCESS) {
        SLuint32 capabilities;
        result |= (*player)->GetInterface(player, SL_IID_PLAY, &play);
        result |= (*player)->GetInterface(player, SL_IID_BUFFERQUEUE, &bufferQueue);
        result |= (*player)->GetInterface(player, SL_IID_VOLUME, &volume);
        result |= (*volume)->GetMaxVolumeLevel(volume, &maxVolume);
        result |= (*player)->GetInterface(player, SL_IID_PLAYBACKRATE, &playbackRate);
        result |= (*playbackRate)->GetRateRange(playbackRate, 0, &minRate, &maxRate, &rateStep, &capabilities);
        if (result == SL_RESULT_SUCCESS)
            return true;
    }
    Stop();
    return false;
}

/** Does nothing in the Android build. */
void AudioSource::SetAttenuation(float minDistance, float maxDistance) {}

AudioListener::AudioListener(const FVec3& startPosition) : position(startPosition) {
    forward = FVec3(0, 0, -1.0f);
    up = FVec3(0, 1.0f, 0);
    gain = 1.0f;
}

bool AudioListener::Apply() { return true; }
AudioListener::~AudioListener() {}

void AudioListener::SetOrient(const FVec3& newPosition, const FVec3& newForward, const FVec3& newUp) {
    position = newPosition;
    forward = newForward;
    up = newUp;
}

void AudioListener::SetGain(float value) { gain = value; }
float AudioListener::GetGain() { return gain; }
void AudioListener::SetVelocity(const FVec3& value) { velocity = value; }

AudioManager::AudioManager() { memset(this, 0, sizeof(AudioManager)); }
AudioManager::~AudioManager() { Release(); }

void AudioManager::Release() {
    for (u32 i = 0; i < sourceCount; i++) {
        if (sources[i]) {
            delete sources[i];
            sources[i] = 0;
        }
        sources[i] = 0;
    }
    AudioEffect* effect = effects;
    while (effect) {
        AudioEffect* next = effect->next;
        delete effect;
        effect = next;
    }
    effects = 0;
    if (listener) {
        delete listener;
        listener = 0;
    }
    (*outputMix)->Destroy(outputMix);
    (*engineObject)->Destroy(engineObject);
    engineObject = 0;
    engine = 0;
}

void AudioManager::Init() {
    SLresult result = slCreateEngine(&engineObject, 0, 0, 0, 0, 0);
    ASSERT_SUCCESS(result, 578);
    result = (*engineObject)->Realize(engineObject, SL_BOOLEAN_FALSE);
    ASSERT_SUCCESS(result, 583);
    result = (*engineObject)->GetInterface(engineObject, SL_IID_ENGINE, &engine);
    ASSERT_SUCCESS(result, 588);
    result = (*engine)->CreateOutputMix(engine, &outputMix, 0, 0, 0);
    ASSERT_SUCCESS(result, 593);
    result = (*outputMix)->Realize(outputMix, SL_BOOLEAN_FALSE);
    ASSERT_SUCCESS(result, 598);

    sourceCount = 0;
    SLEngineCapabilitiesItf capabilities;
    SLint16 maxVoices = 0;
    SLint16 freeVoices = 0;
    SLboolean isAbsoluteMax = 0;
    result = (*engineObject)->GetInterface(engineObject, SL_IID_ENGINECAPABILITIES, &capabilities);
    if (result == SL_RESULT_SUCCESS) {
        result = (*capabilities)
                     ->QueryAvailableVoices(capabilities, SL_VOICETYPE_2D_AUDIO, &maxVoices, &isAbsoluteMax, &freeVoices);
        ASSERT_SUCCESS(result, 613);
        if (maxVoices >= 16)
            maxVoices = 15;
    } else {
        maxVoices = 15;
    }
    sourceCount = maxVoices;
    for (u32 i = 0; i < sourceCount; i++)
        sources[i] = new AudioSource();
    listener = new AudioListener(FVec3(0, 0, 0));
    SetMasterGain(1.0f);
}

/** ORIGINAL BEHAVIOR: whatever the volume is, sounds that are playing are muted. */
void AudioManager::SetMasterGain(float gain) {
    if (listener)
        listener->SetGain(gain);
    for (u32 i = 0; i < sourceCount; i++)
        if (sources[i]->IsPlaying())
            sources[i]->Mute();
}

/** Does nothing in the Android build. */
void AudioManager::RestoreContext() {}
/** Does nothing in the Android build. */
void AudioManager::ClearContext() {}

AudioEffect* AudioManager::CreateEffect(void* wav, u32 wavSize) {
    AudioEffect* effect = new AudioEffect(wav, wavSize);
    effect->next = effects;
    effects = effect;
    if (effect->next)
        effect->next->previous = effect;
    return effect;
}

/** Stops the sound wherever it plays and deletes it. */
bool AudioManager::ReleaseEffect(AudioEffect* effect) {
    for (u32 i = 0; i < sourceCount; i++) {
        if (sources[i]->effect == effect) {
            sources[i]->Stop();
            sources[i]->effect = 0;
        }
    }
    for (AudioEffect* other = effects; other; other = other->next) {
        if (other == effect) {
            if (effect->previous)
                effect->previous->next = effect->next;
            if (effect->next)
                effect->next->previous = effect->previous;
            if (effects == effect)
                effects = effect->next;
            delete other;
            return true;
        }
    }
    return false;
}

/** The next source that is not busy, or else one that may be cut off; -1 if there is none. */
u32 AudioManager::FreeSlot() {
    u32 start = nextSource;
    bool force = false;
    do {
        u32 slot = nextSource;
        do {
            AudioSource* source = sources[slot];
            bool busy = source->loop || source->IsPlaying();
            nextSource = (slot + 1) % sourceCount;
            if (!busy || force)
                return slot;
            slot = nextSource;
        } while (slot != start);
        for (u32 i = 0; i < sourceCount; i++) {
            slot = (start + i) % sourceCount;
            if (!sources[slot]->loop && !sources[slot]->highPriority) {
                nextSource = slot;
                force = true;
                break;
            }
        }
    } while (force);
    return -1;
}

/** ORIGINAL BEHAVIOR: the distances are not used, so the sound is as loud from anywhere. */
AudioSource* AudioManager::PlayAttenuation(AudioEffect* effect, float gain, float pitch, float minDistance,
                                           float maxDistance, bool loop, const FVec3* position) {
    u32 slot = FreeSlot();
    if (slot == (u32)-1)
        return 0;
    if (!position)
        position = &listener->position;
    AudioSource* source = sources[slot];
    source->Stop();
    if (source->SetEffect(effect) == true) {
        source->SetPlaying();
        source->SetLoop(loop);
        source->SetPosition(*position);
        source->SetVelocity(FVec3(0, 0, 0));
        source->SetPitch(pitch);
        source->SetGain(gain);
        source->SetAttenuation(minDistance, maxDistance);
        source->Play();
        return source;
    }
    return 0;
}

void AudioManager::Pause() {
    for (u32 i = 0; i < sourceCount; i++)
        if (sources[i]->IsPlaying())
            sources[i]->Pause();
}

void AudioManager::Resume() {
    for (u32 i = 0; i < sourceCount; i++)
        if (sources[i]->IsPlaying() && sources[i]->IsPaused())
            sources[i]->Resume();
}

void AudioManager::DuckSources(AudioSource* except, float duck) {
    for (u32 i = 0; i < sourceCount; i++)
        if (sources[i] != except)
            sources[i]->SetDuck(duck);
}

/** ORIGINAL BEHAVIOR: the sound is muted unless the main volume is full. */
AudioSource* AudioManager::Play(AudioEffect* effect, float gain, float pitch, bool loop, const FVec3* position,
                                bool highPriority) {
    u32 slot = FreeSlot();
    if (slot == (u32)-1)
        return 0;
    AudioSource* source = sources[slot];
    if (!position)
        position = &listener->position;
    source->Stop();
    if (source->SetEffect(effect) == true) {
        source->SetPlaying();
        source->SetLoop(loop);
        source->SetHighPriority(highPriority);
        source->SetPosition(*position);
        source->SetVelocity(FVec3(0, 0, 0));
        source->SetPitch(pitch);
        source->SetGain(gain);
        source->Play();
        if (GetMasterGain() < 1.0f)
            source->Mute();
        return source;
    }
    return 0;
}

float AudioManager::GetMasterGain() { return listener ? listener->GetGain() : 0.0f; }

void AudioManager::SetListener(const Matrix44& camera) {
    if (listener) {
        FVec3 position(camera.m[3][0], camera.m[3][1], camera.m[3][2]);
        FVec3 forward(-camera.m[2][0], -camera.m[2][1], -camera.m[2][2]);
        FVec3 up(camera.m[1][0], camera.m[1][1], camera.m[1][2]);
        listener->SetOrient(position, forward, up);
    }
}

void AudioManager::SetListenerVelocity(const FVec3& velocity) {
    if (listener)
        listener->SetVelocity(velocity);
}

/** Stops all sounds but the looping ones. */
void AudioManager::Stop() {
    for (u32 i = 0; i < sourceCount; i++)
        if (sources[i] && sources[i]->player && !sources[i]->loop)
            sources[i]->Stop();
}

// Music. Java plays it.

bool AudioBeginMusic(const char* path, bool loop) {
    if (strcmp(path, currentTrackResource) != 0) {
        memcpy(currentTrackResource, path, strlen(path) + 1);
        g_bMusicMuted = false;
        engine_PlayMusic(path, loop);
    }
    return true;
}

bool AudioStopMusic() {
    currentTrackResource[0] = 0;
    g_bMusicMuted = false;
    engine_StopMusic();
    return true;
}

bool AudioPauseMusic() {
    engine_PauseMusic();
    return true;
}

bool AudioResumeMusic() {
    engine_ResumeMusic();
    return true;
}

bool AudioRestartMusic() {
    g_bMusicMuted = false;
    engine_RestartMusic();
    return true;
}

bool AudioSetMusicVolume(float volume) {
    engine_SetMusicVolume(volume);
    return true;
}
