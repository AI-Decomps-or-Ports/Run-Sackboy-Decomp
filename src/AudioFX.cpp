#include "AudioFX.h"

#include "Audio.h"
#include "CopyText.h"
#include "Resource.h"

struct AppMain {
    static bool GetSFXEnabled();
};

namespace AudioFX {

/** Loads the sounds in front of a group's end mark. */
void Load(ID group) {
    char name[128];
    for (int i = group - 1; i >= 0; i--) {
        if (!g_samples[i].name)
            break;
        CopyText(name, g_samples[i].name);
        g_samples[i].effect = Resource::LoadAudioEffect(name);
    }
}

void Release(ID group) {
    for (int i = group - 1; i >= 0; i--) {
        if (!g_samples[i].name)
            break;
        AudioManager::g_audioManager.ReleaseEffect(g_samples[i].effect);
        g_samples[i].effect = 0;
    }
}

AudioSource* Play(ID id, float pitch, float gain, bool loop, bool highPriority) {
    if (AppMain::GetSFXEnabled() == true && g_samples[id].effect)
        return AudioManager::g_audioManager.Play(g_samples[id].effect, gain, pitch, loop, 0, highPriority);
    return 0;
}
}
