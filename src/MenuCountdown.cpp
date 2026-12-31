#include "MenuCountdown.h"
#include "AppMainInline.h"

namespace Menu {

const float TIME_PER_NUMBER = 0.7f;

void Countdown::OnBeginEnter() {
    pie->SetRotation(0);
    timeLeft = TIME_PER_NUMBER;
    count = 3;
    snprintf(number, sizeof number, "%d", count);
    numberText->SetText(number);
    justEntered = true;
}

int Countdown::OnUpdate(float deltaTime) {
    if (justEntered) {
        justEntered = false;
        PlaySound(0x4f);
    }
    timeLeft -= deltaTime;
    if (timeLeft < 0) {
        count--;
        timeLeft = TIME_PER_NUMBER;
        if (count > 0)
            PlaySound(0x4f);
    }
    if (count) {
        float done = 1.0f - timeLeft / TIME_PER_NUMBER;
        pie->SetRotation(done);
        snprintf(number, sizeof number, "%d", count);
        numberText->SetText(number);
        numberText->SetRotation(done * 30.0f - 20.0f);
    } else {
        Flush(true, 0);
        Flush(true, 1);
        AppMain::SetPaused(false);
        AppMain::ResumeAudio();
        PlaySound(0x50);
    }
    return 0;
}

void Countdown::OnRelease(Widget* widget) {}

}
