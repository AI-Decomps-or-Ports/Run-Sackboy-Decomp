#include "StickerBook.h"

#include "AppMain.h"
#include "Menu.h"
#include "Particle.h"
#include "ToolTipManager.h"

namespace AudioFX {
void Load(ID group);
void Release(ID group);
}

void AudioBeginMusic(const char* path, bool loop);
void AudioStopMusic();

namespace AppMain {
Particle::Manager* GetParticleSystem();
void LoadFeTex();
void LoadStickerTex();
void SetCameraUp(const FVec3& up);
void SetCameraPos(const FVec3& position);
void SetCameraFocus(const FVec3& focus);
}

/** Does a bit of the loading in every frame. True once all of it is done. */
bool StickerBook::LoadStep(int step) {
    switch (step) {
    case 0:
        AudioStopMusic();
        break;
    case 5:
        AppMain::GetParticleSystem()->Reset();
        AppMain::GetParticleSystem()->SetBoundsMin(FVec2(-10.0f, -0.25f));
        AppMain::GetParticleSystem()->SetBoundsMax(FVec2(10.0f, 30.0f));
        AppMain::LoadFeTex();
        break;
    case 6:
        AppMain::LoadStickerTex();
        break;
    case 7:
        AudioFX::Load((AudioFX::ID)27);
        break;
    }
    return step > 7;
}

/** The music of the credits plays here, at a quarter of the volume. */
void StickerBook::Enter() {
    AppMain::SetCameraUp(FVec3(0.0f, 1.0f, 0.0f));
    AppMain::SetCameraPos(FVec3(0.0f, 5.0f, 20.0f));
    AppMain::SetCameraFocus(FVec3(0.0f, 5.0f, 0.0f));
    AudioSetMusicVolume(AppMain::GetMusicVolume() * 0.25f);
    AudioBeginMusic("credits", true);
    Menu::PushPage((Menu::Page*)&menu, 0, false);
}

void StickerBook::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {}

void StickerBook::Exit() {
    AppMain::GetPlayerState()->SaveState();
    AudioFX::Release((AudioFX::ID)27);
    Menu::Flush(false, 0);
    Menu::SetPage(0, 0);
    AppMain::ReleaseFeTex();
    AppMain::ReleaseStickerTex();
}

void StickerBook::UpdateFrame(float deltaTime) { AppMain::GetToolTipManager()->Update(deltaTime); }
