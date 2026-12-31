#include "MenuCountdown.h"

namespace Menu {

/** The pause screen of the playable credits. */
struct PauseCredits : Page {
    Widget* resumeButton;        /* 0x44 */
    Widget* resumeImage;         /* 0x48 */
    Widget* resumeText;          /* 0x4c */
    Widget* quitButton;          /* 0x50 */
    Widget* quitImage;           /* 0x54 */
    Widget* quitText;            /* 0x58 */
    Countdown countdown;         /* 0x5c */

    PauseCredits();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

PauseCredits::PauseCredits() {
    FVec2 centre = MakeVec2(AppMain::GetLogicalWidth() * 0.5f, AppMain::GetLogicalHeight() * 0.5f);
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();

    Widget* w = AddImage((Hud::Image)0x8f, MakeVec2(centre.x - 100.0f, centre.y), -1, TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    quitImage = w;
    w = AddText(quitImage->position + MakeVec2(0, -65.0f), 1.0f, 0xa2, TRANSITION_FROM_TOP);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetFont(0xf);
    w->SetRotation(-10.0f);
    quitText = w;
    w = AddBox(quitImage->GetPosition(), MakeVec2(118.0f, 118.0f), "", TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    w->sound = 1;
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_BLUE);
    quitButton = w;

    w = AddImage((Hud::Image)0x90, MakeVec2(centre.x + 100.0f, quitImage->GetPosition().y), -1, TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    resumeImage = w;
    w = AddText(resumeImage->position + MakeVec2(0, -65.0f), 1.0f, 0xa1, TRANSITION_FROM_TOP);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetFont(0xf);
    w->SetRotation(-10.0f);
    resumeText = w;
    w = AddBox(resumeImage->GetPosition(), MakeVec2(118.0f, 118.0f), "", TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    w->sound = 1;
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->colour = Colour(COLOUR_BLUE);
    resumeButton = w;

    AddBox(MakeVec2(-1.0f, -1.0f), MakeVec2(width + 1.0f, height + 1.0f), 0, TRANSITION_FADE)->colour = COLOUR_BLACK;
    strcpy(name, "pause credits");
}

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
