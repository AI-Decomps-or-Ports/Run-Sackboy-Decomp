#include "MenuPauseCredits.h"
#include "AppMainInline.h"

namespace Menu {

void PauseCredits::OnBeginEnter() {
    quitButton->colour = Colour(COLOUR_BLUE);
    resumeButton->colour = Colour(COLOUR_BLUE);
}

int PauseCredits::OnUpdate(float deltaTime) {
    resumeButton->colour = pressedWidget == resumeButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE);
    quitButton->colour = pressedWidget == quitButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE);
    return 0;
}

void PauseCredits::OnRelease(Widget* widget) {
    if (widget == resumeButton) {
        PopPage(0, false);
        AppMain::SetPaused(false);
        AppMain::ResumeAudio();
    } else if (widget == quitButton) {
        Flush(false, 0);
        Flush(false, 1);
        AppMain::SetPaused(false);
        AppMain::ResumeAudio();
        AppMain::StopAudio();
        PlaySound(2);
        AppMain::EndRun();
    }
}

}
