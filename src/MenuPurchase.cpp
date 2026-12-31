#include "MenuPurchase.h"
#include "Tether.h"
#include <math.h>

namespace Menu {

void Purchase::OnFinishExit() { AppMain::g_pTether->SetRgba(g_menuColours.tether); }
void Purchase::RenderFramePostMenu2D(PrimitiveBuffer* buffer) { stash.RenderFramePostMenu2D(buffer); }

/** Sets the texts and pictures above and below what is bought. */
void Purchase::SetBubbleHeartsStrImg(int stringId, int stringId2, Hud::Image image, Hud::Image image2) {
    titleText->SetText(stringId);
    titleText2->SetText(stringId2);
    titleImages[0]->SetImage(image);
    titleImages[1]->SetImage(image2);
}

EMIT static Purchase* CreatePurchase() { return new Purchase; }
int Purchase::OnUpdate(float deltaTime) {return 0;}
void Purchase::OnBeginEnter() {}
void Purchase::OnRelease(Widget* w) {}

}
