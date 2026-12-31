#include "AppMainInline.h"
#include "MenuMain.h"

enum FESceneFocus { SCENE_FOCUS_MAIN };
void FrontendSetSceneFocus(FESceneFocus focus);

namespace Menu {

EMIT static Main* CreateMain() { return new Main; }

/** Draws the panel behind a dialog, on its way from its hidden place, and the shine on it. */
void Poppit::Render(PrimitiveBuffer* buffer) {
    float amount = shown;
    if (amount > 0) {
        FVec2 place = position;
        FVec2 extent = size;
        FVec2 fromPlace = hiddenPosition;
        FVec2 fromExtent = hiddenSize;
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        float hidden = 1.0f - amount;
        extent.x += hidden * (fromExtent.x - extent.x);
        extent.y += hidden * (fromExtent.y - extent.y);
        place.x += hidden * (fromPlace.x - place.x);
        place.y += hidden * (fromPlace.y - place.y);
        FVec2 centre(place.x + extent.x * 0.5f, place.y + extent.y * 0.5f);
        float left = centre.x - extent.x * 0.5f;
        Hud::AddBorderSprite((Hud::Image)image, buffer, left, centre.y - extent.y * 0.5f, extent.x, extent.y, 16.0f, 0xffffffff);
        float width = extent.x * 0.8f;
        float height = extent.y * 0.8f;
        Hud::AddStretchSprite((Hud::Image)0x14, buffer, left + 2.0f, centre.y - height * 0.5f, width, height, 0xaaffffff, 1.0f);
    }
}

void Main::OnBeginEnter() {
    if (AppMain::g_pFrontEnd) {
        AppMain::g_pFrontEnd->costumeScreenActive = false;
        AppMain::g_pFrontEnd->customScreenActive = false;
    }
    FrontendSetSceneFocus(SCENE_FOCUS_MAIN);
    playButton->SetEnabled(true);
    shopButton->SetEnabled(true);
    shopButton->SetVisible(true);
    stash.SetVisible(true);
    stash.Refresh();
}

int Main::OnUpdate(float deltaTime) { return 0; }

void Main::OnRelease(Widget* widget) {
    if (playButton == widget) {
        Flush(false, 0);
        Flush(false, 1);
        AppMain::RequestScreen(AppMain::g_pGame);
        locked = false;
        return;
    }
    if (!locked && shopButton == widget)
        PushPage(&shoppit, 0, false);
    if (resetButton == widget) {
        Resource::HashPlayerID owner = AppMain::g_playerState.owner;
        Resource::FacebookResetScore();
        World::g_bHardMode = false;
        AppMain::g_playerState.Reset();
        AppMain::g_playerState.owner = owner;
        AppMain::g_playerState.SaveState();
        AppMain::RequestScreen(AppMain::g_pGame);
    }
}

}
