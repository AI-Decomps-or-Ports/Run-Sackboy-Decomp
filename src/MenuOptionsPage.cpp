#include "MenuOptionsPage.h"
#include "AppMainInline.h"
#include "MenuNagPage.h"
#include <math.h>
#include <time.h>

namespace Menu {

EMIT static MenuOptions* CreateMenuOptions() { return new MenuOptions; }

static inline u32 WithAlpha(u32 colour, u32 alpha) { return (colour & 0xffffff) | (alpha << 24); }

void MenuOptions::OnBeginEnter() {
    oldTutorialDone = (AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE) != 0;
    colour = COLOUR_WHITE;
    fade = 1.0f;
    statusText->colour = 0xffffff;
    statusText->SetVisible(false);
    statusText->SetText(0x90);
    CentreStatusText();
    restoring = false;
    arrowPhase = 0;
    scrollSpeed = 0;
    restoreTime = 0;
    InitLayout();
    UpdateButtons();
}

void MenuOptions::OnBeginExit() { AppMain::g_playerState.SaveState(); }

EMIT inline int MenuOptions::OnUpdate(float deltaTime) {
    bool facebook = Resource::FacebookHasPublishPermissions();
    items[SETTING_FACEBOOK].Show(0x1d3, facebook);
    UpdateButtons();
    if (restoring) {
        static u32 uUpdate = 0;
        if (uUpdate++ >= 60) {
            uUpdate = 0;
            int purchase = Resource::IapGetRestorePurchaseState();
            bool early = restoreTime < 1.0f;
            switch (purchase) {
                case 0:
                    restoring = false;
                    restoreTime = 0;
                    break;
                case 1:
                    restoreTime = 0;
                    break;
                case 4:
                    restoring = false;
                    break;
            }
        }
    }
    return 0;
}

/** Draws the shadows at both ends of the row and the two pulsing arrows. */
void MenuOptions::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {
    float shown = entering ? transitionTime * 5.0f : 1.0f;
    if (exiting) {
        shown = transitionTime * -5.0f + 1.0f;
        if (shown > 1.0f)
            return;
    }
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    u32 alpha = (int)(shown * 255.0f);
    u32 dark = alpha << 24;
    float shadowWidth = width * 0.35f;
    float top = height - (height * 0.5f - 20.0f);
    buffer->SetTexture(0);
    buffer->AddTriangle(FVec2(0, top), FVec2(shadowWidth, top), FVec2(shadowWidth, height), dark, 0, 0);
    buffer->AddTriangle(FVec2(shadowWidth, height), FVec2(0, height), FVec2(0, top), 0, dark, dark);
    float right = width - shadowWidth;
    buffer->AddTriangle(FVec2(right, top), FVec2(width, top), FVec2(width, height), 0, dark, dark);
    buffer->AddTriangle(FVec2(width, height), FVec2(right, height), FVec2(right, top), dark, 0, 0);

    arrowPhase += 0.1f;
    u32 arrowColour = WithAlpha(colour, alpha);
    float pulse = sinf(arrowPhase) * 0.25f;
    if (pulse < 0)
        pulse = -pulse;
    float scale = pulse + 1.0f;
    Hud::AddRotatedSprite((Hud::Image)0xbd, buffer, 25.0f, height * 0.75f, scale, 90.0f * (3.14159f / 180.0f), arrowColour, 0);
    Hud::AddRotatedSprite((Hud::Image)0xbd, buffer, width - 25.0f - Hud::GetImageHeight((Hud::Image)0xbd), height * 0.75f,
                          scale, 270.0f * (3.14159f / 180.0f), arrowColour, 0);
}

void MenuOptions::OnRelease(Widget* widget) {
    if (backButton == widget) {
        if (oldTutorialDone != ((AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE) != 0))
            AppMain::g_pGame->world->ResetWorldFromOptions();
        PopPage(0, false);
    } else if (buttons[1].button == widget) {
        if (!AppMain::g_pNagPage->active && !GetPage(1)) {
            AppMain::g_pNagPage->Setup(0x24, 0x4e, 0x50, 2, true, 0x4f, IMAGE_NONE, 0x9e, IMAGE_NONE, 0);
            PushPage(AppMain::g_pNagPage, 1, true);
        }
    } else if (buttons[2].button == widget) {
        Resource::OpenURL("http://www.google.com/policies/privacy/partners/");
    } else if (buttons[0].button == widget) {
        if (oldTutorialDone != ((AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE) != 0))
            AppMain::g_pGame->world->ResetWorldFromOptions();
        Flush(false, 0);
        Flush(false, 1);
        PlaySound(2);
        AppMain::g_pGame->creditsActive = true;
        if (AppMain::g_pCurrentScreen && AppMain::g_pCurrentScreen == AppMain::g_pGame)
            AppMain::g_pGame->introScreenPage.runAgainMode = true;
        AppMain::RequestScreen(AppMain::g_pGame);
    } else {
        for (u32 i = 0; i < ITEMS; i++) {
            if (items[i].box.widget == widget || items[i].button == widget) {
                ToggleSetting(i);
                return;
            }
        }
    }
}

/** ORIGINAL BEHAVIOR: with the lower two qualities a progress bit goes on and off with each change. */
void MenuOptions::ToggleSetting(int setting) {
    bool off = false;
    switch (setting) {
        case SETTING_ANALYTICS:
            off = !(AppMain::g_playerState.progress & 0x4000);
            if (!off) {
                AppMain::g_playerState.progress -= 0x4000;
            } else {
                AppMain::g_playerState.progress |= 0x4000;
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)0x14, GameConfig::GetAnalyticsReportCode());
                AppMain::g_analytics.SendEvent((AnalyticsTracker)0, "Analytics", "Status", "Disabled", 1);
                AppMain::g_analytics.Enable(false);
            }
            AppMain::g_playerState.dirty = true;
            break;
        case SETTING_SOUND:
            off = !(AppMain::g_playerState.progress & 0x2000);
            if (!off) {
                AppMain::g_playerState.progress -= 0x2000;
                AudioManager::g_audioManager.SetMasterGain(1.0f);
            } else {
                AppMain::g_playerState.progress |= 0x2000;
                AudioManager::g_audioManager.SetMasterGain(0);
            }
            AppMain::g_playerState.dirty = true;
            break;
        case SETTING_MUSIC:
            off = !(AppMain::g_playerState.progress & 1);
            if (!off) {
                AppMain::g_playerState.progress -= 1;
                AppMain::SetMusicVolume(1.0f);
            } else {
                AppMain::g_playerState.progress |= 1;
                AppMain::SetMusicVolume(0);
            }
            AppMain::g_playerState.dirty = true;
            break;
        case SETTING_TUTORIAL: {
            u32 done = AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE;
            if (done) {
                AppMain::g_playerState.progress -= PROGRESS_TUTORIAL_DONE;
                AppMain::g_playerState.purchases -= 1 << 14;
                AppMain::g_pGame->world->SetTutorialActive(true);
            } else {
                AppMain::g_playerState.progress |= PROGRESS_TUTORIAL_DONE;
                AppMain::g_playerState.purchases |= 1 << 14;
                AppMain::g_pGame->world->SetTutorialActive(false);
            }
            AppMain::g_playerState.dirty = true;
            off = !done;
            break;
        }
        case SETTING_FACEBOOK:
            if (Resource::FacebookHasPublishPermissions() == true) {
                AppMain::FacebookLogout();
                Resource::FacebookLogout();
            } else if (Resource::IsInternetAvailable() == true) {
                Resource::FacebookLogin(!(AppMain::g_playerState.progress & 0x10000));
            } else {
                time_t now;
                ::time(&now);
                if ((u32)now > noInternetTime + 3) {
                    noInternetTime = now;
                    Resource::ShowSystemNoInternet();
                }
            }
            return;
        case SETTING_QUALITY: {
            AppMain::g_playerState.quality++;
            if (AppMain::g_playerState.quality > 2)
                AppMain::g_playerState.quality = 0;
            ShowQuality();
            u32 progress = AppMain::g_playerState.progress;
            AppMain::g_playerState.progress = ((AppMain::g_playerState.quality < 2) & (progress >> 28)) ? progress - (1 << 28) : progress | (1 << 28);
            AppMain::g_playerState.dirty = true;
            break;
        }
    }
    if (setting != SETTING_QUALITY)
        items[setting].Show(!off);
}

void MenuOptions::OptionItem::SetTickOrCross(bool ticked) {
    if (ticked == true) {
        tick.widget->SetImage((Hud::Image)0xd5);
        tick.scale = 0.4f;
    } else {
        tick.widget->SetImage((Hud::Image)0x166);
        tick.scale = 1.0f;
    }
}

void MenuOptions::OptionItem::UpdateScalePos() {
    text.Update();
    icon.Update();
    box.Update();
    tick.Update();
}

void MenuOptions::OptionItem::Enable(bool enabled, float alpha) {
    text.widget->SetEnabled(enabled);
    icon.widget->SetEnabled(enabled);
    box.widget->SetEnabled(enabled);
    tick.widget->SetEnabled(enabled);
    button->SetEnabled(enabled);
    u32 level = (u32)(alpha * 255.0f);
    text.widget->textColour = (level << 24) | 0xffffff;
    button->colour = (button->colour & 0xffffff) | (level << 24);
    icon.widget->colour = (icon.widget->colour & 0xffffff) | (level << 24);
    box.widget->colour = (box.widget->colour & 0xffffff) | (level << 24);
    tick.widget->colour = (tick.widget->colour & 0xffffff) | (level << 24);
}

void MenuOptions::InitLayout() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float centreY = height * 0.5f;
    float volume = AppMain::g_musicVolume;
    items[SETTING_MUSIC].Show(0xaa, volume > 0);
    items[SETTING_SOUND].Show(0xac, !(AppMain::g_playerState.progress & 0x2000));
    items[SETTING_ANALYTICS].Show(0x1d1, !(AppMain::g_playerState.progress & 0x4000));
    bool facebook = Resource::FacebookHasConnection();
    items[SETTING_FACEBOOK].Show(0x1d3, facebook);
    items[SETTING_TUTORIAL].Show(0x1d5, !(AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE));
    ShowQuality();
    items[SETTING_QUALITY].box.widget->SetVisible(false);
    items[SETTING_QUALITY].tick.widget->SetVisible(false);

    itemDistance = width / 5.0f;
    if (firstItemX > 0.1f)
        firstItemX = itemDistance * (firstItemX + 2.0f) * 0.5f;
    float y = height + centreY * -0.5f;
    for (int i = 0; i < ITEMS; i++)
        items[i].button->SetPosition(FVec2(firstItemX + itemDistance * i, y));
    firstItemX = 0;
}

/** Moves the row with the finger, lets it roll on and come to rest, and shows how restoring the purchases goes. */
EMIT inline void MenuOptions::UpdateButtons() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float centreX = width * 0.5f;
    Widget* pressed = pressedWidget;
    if (!restoring && AppMain::TouchTestRect(FVec2(0, height * 0.5f), FVec2(width, height * 0.5f), 0, false)) {
        float drag = AppMain::TouchGetDragDelta(false).x;
        float limit = AppMain::g_resolutionScalarRecip * 40.0f;
        if (drag > limit)
            drag = limit;
        if (drag < -limit)
            drag = -limit;
        scrollSpeed = drag;
        for (int i = 0; i < ITEMS; i++) {
            items[i].button->SetX(items[i].button->position.x + drag);
            items[i].SetTickOrCross(items[i].tick.widget->colour == Colour(COLOUR_ON));
        }
    } else if (Abs(scrollSpeed) > 1.5f) {
        scrollSpeed *= 0.9f;
        for (int i = 0; i < ITEMS; i++)
            items[i].button->SetX(scrollSpeed + items[i].button->position.x);
    } else {
        for (u32 i = 0; i < ITEMS; i++) {
            float distance = centreX - items[i].button->position.x;
            if (Abs(distance) <= itemDistance * 0.5f) {
                distance *= 0.1f;
                for (int j = 0; j < ITEMS; j++)
                    items[j].button->SetX(items[j].button->position.x + distance);
                break;
            }
        }
    }

    float nearDistance = itemDistance * 1.5f;
    if (restoring) {
        fade -= 0.05f;
        if (fade < 0.2f)
            fade = 0.2f;
    } else {
        fade += 0.05f;
        if (fade > 1.0f)
            fade = 1.0f;
    }
    if (statusText->flags & WIDGET_VISIBLE) {
        statusText->textColour = ((u32)(((fade - 0.2f) / -0.8f + 1.0f) * 255.0f) << 24) | 0xffffff;
        if (restoring) {
            bool waiting = false;
            int purchase = Resource::IapGetRestorePurchaseState();
            bool early = restoreTime < 1.0f;
            switch (purchase) {
                case 1:
                    waiting = true;
                    break;
                case 2:
                    if (early) {
                        waiting = true;
                    } else {
                        statusText->SetText(0xe1);
                        CentreStatusText();
                    }
                    break;
                case 3:
                    if (early) {
                        waiting = true;
                    } else {
                        statusText->SetText(0x1ed);
                        CentreStatusText();
                    }
                    break;
                case 4:
                    if (early) {
                        waiting = true;
                    } else {
                        statusText->SetText(0x1ed);
                        CentreStatusText();
                    }
                    break;
                case 5:
                    if (early) {
                        waiting = true;
                    } else {
                        statusText->SetText(0x1fa);
                        CentreStatusText();
                    }
                    break;
            }
            if (waiting) {
                static int nCounter = 0;
                nCounter++;
                if (nCounter <= 6)
                    snprintf(statusString, sizeof statusString, "%s", GetLoc(0x90, Resource::GetLocale()));
                else if (nCounter <= 13)
                    snprintf(statusString, sizeof statusString, "%s.", GetLoc(0x90, Resource::GetLocale()));
                else if (nCounter <= 20)
                    snprintf(statusString, sizeof statusString, "%s..", GetLoc(0x90, Resource::GetLocale()));
                else if (nCounter <= 27)
                    snprintf(statusString, sizeof statusString, "%s...", GetLoc(0x90, Resource::GetLocale()));
                else
                    nCounter = 0;
                statusText->SetText(0x90);
                CentreStatusText();
                statusText->SetText(statusString);
            }
            restoreTime += 1.0f / 60.0f;
            if (restoreTime > 3.0f) {
                restoreTime = 0;
                restoring = false;
            }
        }
    }

    u32 alpha = (u32)(fade * 255.0f);
    u32 faded = (alpha << 24) | 0xffffff;
    for (int i = 0; i < BUTTONS; i++) {
        buttons[i].text->textColour = faded;
        buttons[i].image->colour = WithAlpha(buttons[i].image->colour, alpha);
        buttons[i].button->SetEnabled(!restoring);
        buttons[i].button->colour = WithAlpha(pressed == buttons[i].button ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE), alpha);
    }
    colour = faded;
    for (int i = 0; i < DECORATIONS; i++) {
        if (decorations[i]) {
            decorations[i]->SetEnabled(!restoring);
            decorations[i]->textColour = WithAlpha(decorations[i]->textColour, alpha);
            decorations[i]->colour = colour;
        }
    }
    backButton->SetEnabled(!restoring);
    backButton->colour = colour;

    for (int i = 0; i < ITEMS; i++) {
        OptionItem& item = items[i];
        if (!restoring) {
            bool on;
            if (item.box.widget == pressed || item.button == pressed)
                on = ((item.tick.widget->colour ^ Colour(COLOUR_OFF)) & 0xffffff) == 0;
            else
                on = ((item.tick.widget->colour ^ Colour(COLOUR_ON)) & 0xffffff) == 0;
            item.SetTickOrCross(on);
        }
        item.Enable(!restoring, fade);
        FVec2 position = item.button->GetPosition();
        if (position.x < -itemDistance) {
            Widget* neighbour = i != 0 ? items[i - 1].button : items[ITEMS - 1].button;
            position.x = itemDistance + neighbour->position.x;
            item.button->SetPosition(position);
        } else if (position.x > width + itemDistance) {
            Widget* neighbour = i != ITEMS - 1 ? items[i + 1].button : items[0].button;
            position.x = neighbour->position.x - itemDistance;
            item.button->SetPosition(position);
        }
        float distance = Abs(centreX - position.x);
        float scale;
        if (distance < nearDistance) {
            scale = (1.0f - distance / nearDistance) * 0.4f + 0.6f;
            item.box.widget->SetEnabled(true);
            item.button->SetEnabled(true);
        } else {
            item.box.widget->SetEnabled(false);
            item.button->SetEnabled(false);
            item.SetTickOrCross(item.tick.widget->colour == Colour(COLOUR_ON));
            scale = 0.6f;
        }
        item.button->SetScale(scale);
        item.UpdateScalePos();
    }
}

}
