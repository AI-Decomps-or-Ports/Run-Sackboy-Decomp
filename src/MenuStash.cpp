#include "MenuParts.h"

namespace Menu {

void StashWidgets::SetVisible(bool visible) {
    bubbleImage->SetVisible(visible);
    heartImage->SetVisible(visible);
    bubbleBox->SetVisible(visible);
    heartBox->SetVisible(visible);
    bubbleText->SetVisible(visible);
    heartText->SetVisible(visible);
    multiplierText->SetVisible(visible);
}

}
