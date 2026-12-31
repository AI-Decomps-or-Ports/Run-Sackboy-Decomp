#include "MenuNagPage.h"
#include "Texture.h"
#include <math.h>

namespace Resource {
Texture* LoadTexture(const char* path, bool unknown1, bool unknown2);
const char* IapGetProductPriceString(int product);
void FacebookRequestPublishPermissions();
}

namespace Menu {

EMIT static NagPage* CreateNagPage() { return new NagPage; }

/** The picture for each NagKind. */
static const char* kNagTextures[] = {
    "",
    "Textures/Nags/nag_analytics",
    "Textures/Nags/nag_more_bubbles01",
    "Textures/Nags/nag_costumes01",
    "Textures/Nags/nag_upgrades01",
    "Textures/Nags/nag_costumes01",
    "Textures/Nags/nag_shield01",
    "Textures/Nags/costume0%i_nag",
    "Textures/Nags/save_me_nag",
    "Textures/Nags/save_me_nag",
    "Textures/Nags/nag_jump_high01",
    "Textures/Nags/nag_fb",
    "",
    "",
    "",
    "Textures/Nags/nag_upgrades01",
    "Textures/Nags/nag_stickers01",
    "Textures/Nags/nag_stickers01",
    "Textures/Nags/nag_enemies01",
    "Textures/Nags/nag_fb",
    "Textures/Nags/nag_more_bubbles01",
    "Textures/Nags/double_bubble_nag",
    "Textures/Nags/nag_shop01",
    "Textures/Nags/nag_shop01",
    "Textures/Nags/nag_levelup01",
    "Textures/Nags/nag_missile_jammer",
    "Textures/Nags/nag_fb",
    "Textures/Nags/nag_levelup01",
    "Textures/Nags/nag_earn_multipliers01",
    "",
    "",
    "Textures/Nags/nag_boosts",
    "Textures/Nags/nag_earn_multipliers01",
    "Textures/Nags/nag_earn_multipliers01",
    "Textures/Nags/nag_earn_multipliers01",
    "Textures/Nags/nag_earn_multipliers01",
    "",
    "Textures/Nags/nag_upgrades01",
    "",
    "",
    "Textures/atlas/fe0/button_mega_lucky_chest",
    "",
    "",
    "Textures/Nags/nag_facebook_rewards",
    "Textures/Nags/nag_facebook_rewards",
    "Textures/Nags/nag_lbp3_page1",
    "Textures/Nags/nag_lbp3_page2",
    "Textures/Nags/nag_lbp3_page3",
    "Textures/Nags/nag_lbp3_page4",
    "Textures/Nags/nag_lbp3_page5",
    "Textures/Nags/nag_whats_new",
    "Textures/Nags/nag_upsell_freeBoosts",
    "Textures/Nags/nag_upsell_autoShield",
    "Textures/Nags/nag_upsell_bumper_Football",
    "Textures/Nags/nag_upsell_bumper_HorseRider",
    "Textures/Nags/nag_upsell_bumper_Croc",
    "Textures/Nags/nag_beat_Oddsock",
    "Textures/Nags/nag_beaten_Oddsock",
    "",
    "Textures/Nags/nag_fb",
    ""
};

/** The picture for each group of special stickers; the first ones come with something for the PlayStation Network. */
static const char* kStickerGroupTextures[] = {
    "Textures/Nags/PSN_award_nag",
    "Textures/Nags/gnomes_nag",
    "Textures/Nags/PSN_award_nag03",
    "Textures/Nags/PSN_award_nag04"
};

/** Shows a loaded picture instead of one from the atlases. */
static inline void SetTexture(Widget* widget, Texture* texture) {
    widget->size = FVec2(texture->width, texture->height);
    widget->images[0] = (Hud::Image)0;
    widget->textures[0] = texture;
    widget->UpdateBounds();
}
/** Makes a button a little bigger than its text. */
static inline void FitToText(Widget* button) { button->SetSize(FVec2(button->textSize.x + 30.0f, button->textSize.y + 30.0f)); }

/** Prepares the box; the caller then opens the page. */
void NagPage::Setup(int newKind, int textId, int lowerTextId, int newButtonCount, bool hasText, int firstTextId, Hud::Image firstImage,
                    int titleId, Hud::Image secondImage, float newDuration) {
    closesItself = newDuration > 0;
    duration = newDuration > 0 ? newDuration : 0;
    kind = newKind;
    buttonCount = newButtonCount;
    textureRequested = false;
    buttonTextId = firstTextId;
    unknown131c = 0;
    closeNext = false;
    textureChanged = false;
    if (kind == NAG_NEW_COSTUME) {
        int last = AppMain::g_playerState.stats[82];
        u32 i;
        for (i = 0; i < COSTUME_COUNT; i++) {
            int costume = GetCostumeByUnlockOrder(i);
            if (!(AppMain::g_playerState.costumeOwned[costume] & 7)) {
                snprintf(texturePath, sizeof texturePath, "Textures/Nags/costume0%i_nag", costume == 0 ? 1 : costume);
                i++;
                break;
            }
        }
        if (i == COSTUME_COUNT)
            snprintf(texturePath, sizeof texturePath, "Textures/Nags/costume0%i_nag", last == 0 ? 1 : last);
    } else if (kind == NAG_STICKER_GROUP_STARTED) {
        snprintf(texturePath, sizeof texturePath, "%s", kStickerGroupTextures[g_menuColours.latestGroupCollected]);
    } else if (kind == NAG_STICKER_GROUP_COMPLETED) {
        snprintf(texturePath, sizeof texturePath, "%s", kStickerGroupTextures[g_menuColours.latestGroupCompleted]);
    } else {
        snprintf(texturePath, sizeof texturePath, "%s", kNagTextures[kind]);
    }

    missions.SetVisible(false);
    missions.skipRequested = false;
    shown = false;
    openCostumes = false;
    openUpgrades = false;
    openBubbles = false;
    openBoosts = false;
    active = true;
    panel->SetVisible(false);
    titleText->SetVisible(false);
    text->SetVisible(false);
    lowerText->SetVisible(false);
    closeButton->SetVisible(false);
    buttonImages[0]->SetVisible(false);
    buttons[0]->SetVisible(false);
    buttonImages[1]->SetVisible(false);
    buttons[1]->SetVisible(false);
    buttonImages[0]->SetImage((Hud::Image)0);
    buttonImages[1]->SetImage((Hud::Image)0);
    pictures[0]->SetVisible(false);
    pictures[1]->SetVisible(false);
    pictures[2]->SetVisible(false);
    pictures[3]->SetVisible(false);
    boxes[0]->SetVisible(false);
    boxes[1]->SetVisible(false);

    if (newButtonCount >= 1) {
        buttons[0]->SetPosition(FVec2(centreX, centreY + halfHeight - 75.0f));
        Widget* w = buttons[0];
        w->colour = Colour(COLOUR_SPECIAL);
        if (!hasText) {
            w->SetText(-1);
            w->SetSize(FVec2(114.0f, 114.0f));
            buttonImages[0]->SetImage(firstImage);
            buttonImages[0]->SetPosition(FVec2(centreX, centreY + halfHeight - 75.0f));
        } else {
            w->SetText(buttonTextId);
            w->SetTextAlign(ALIGN_CENTRE);
            w->SetFont(0xc);
            w->textPlacement = TEXT_CENTRE;
            w->align = ALIGN_CENTRE;
            w->textOffset.y = 0;
            w->SetSize(FVec2(217.0f, 70.0f));
        }
        text->SetPosition(FVec2(centreX, centreY - 130.0f));
        lowerText->SetPosition(FVec2(centreX, centreY + 180.0f));
        if (kind == NAG_BUBBLE_SALE)
            snprintf(priceString, sizeof priceString, "%s", Resource::IapGetProductPriceString(Resource::IapFindProduct(AppMain::kProductBubblePackSaleString)));
        else if (kind == NAG_DOUBLE_BUBBLE)
            snprintf(priceString, sizeof priceString, "%s", Resource::IapGetProductPriceString(Resource::IapFindProduct(AppMain::kProductDoubleBubbleString)));
        else if (kind == NAG_HEART_SALE)
            snprintf(priceString, sizeof priceString, "%s", Resource::IapGetProductPriceString(Resource::IapFindProduct(AppMain::kProductHeartPack3String)));
        if (kind >= NAG_LBP3 && kind < NAG_LBP3_LAST) {
            w = buttons[0];
            w->SetPosition(FVec2(centreX, centreY + halfHeight - 65.0f));
            w->SetSize(FVec2(buttons[0]->textSize.x + 30.0f, buttons[0]->textSize.y + 30.0f));
            w->SetFont(0xc);
            w = buttons[1];
            w->SetPosition(FVec2(centreX + halfWidth - 100.0f, centreY + halfHeight - 65.0f));
            w->SetText(0x253);
            w->SetFont(0xc);
            w->textPlacement = TEXT_CENTRE;
            w->align = ALIGN_CENTRE;
            w->textOffset.y = 0;
            FitToText(buttons[1]);
            FitToText(buttons[1]);
        } else if (newButtonCount == 2) {
            buttonImages[1]->SetImage(secondImage);
            buttons[0]->SetPosition(FVec2(centreX - 100.0f, centreY + halfHeight - 65.0f));
            w = buttons[1];
            w->SetSize(FVec2(114.0f, 114.0f));
            w->textPlacement = TEXT_CENTRE;
            w->align = ALIGN_CENTRE;
            w->textOffset.y = 0;
            w->SetPosition(FVec2(centreX + 100.0f, centreY + halfHeight - 65.0f));
            buttonImages[0]->SetPosition(FVec2(centreX - 100.0f, centreY + halfHeight - 65.0f));
        }
    } else {
        text->SetPosition(FVec2(centreX, centreY - 150.0f));
        lowerText->SetPosition(FVec2(centreX, centreY + 220.0f));
    }

    if (kind == NAG_42) {
        Widget* w = pictures[0];
        w->SetImage((Hud::Image)0x177);
        w->SetPosition(FVec2(centreX, centreY + 25.0f));
        w->align = ALIGN_CENTRE;
        w = pictures[1];
        w->SetImage((Hud::Image)0x17b);
        w->SetPosition(FVec2(pictures[0]->position.x + 310.0f, pictures[0]->position.y - 20.0f));
        w->align = ALIGN_CENTRE;
        w = pictures[2];
        w->SetImage((Hud::Image)0x17a);
        w->SetPosition(FVec2(pictures[0]->position.x - 220.0f, pictures[0]->position.y - 15.0f));
        w->align = ALIGN_CENTRE;
        w = pictures[3];
        w->SetImage((Hud::Image)0x179);
        w->SetPosition(FVec2(pictures[0]->position.x + 0.0f, pictures[0]->position.y + 10.0f));
        w->align = ALIGN_CENTRE;
    }

    if (kind >= NAG_MISSION_1 && kind <= NAG_MISSION_3) {
        panel->SetPosition(FVec2(centreX, centreY + halfHeight * -0.5f));
        panel->SetSize(FVec2(size.x, size.y / 2.45f));
        frame[FRAME_BOTTOM]->SetPosition(FVec2(centreX, centreY - 10.0f));
        titleText->SetPosition(FVec2(centreX, centreY - 190.0f));
        text->SetPosition(FVec2(centreX, centreY - 120.0f));
        closeButton->SetPosition(FVec2(centreX + halfWidth, centreY - halfHeight + 30.0f));
    } else if (kind == NAG_LEGAL) {
        panel->SetPosition(panelPosition);
        panel->SetSize(size);
        frame[FRAME_BOTTOM]->SetPosition(FVec2(centreX, centreY + (halfHeight - 10.0f)));
        titleText->SetPosition(FVec2(centreX, centreY - 220.0f));
        text->SetPosition(FVec2(centreX, centreY));
        closeButton->SetPosition(FVec2(centreX + halfWidth - 25.0f, centreY - halfHeight + 25.0f));
        Widget* w = buttons[1];
        w->SetSize(buttons[0]->GetSize());
        w->colour = Colour(COLOUR_SPECIAL);
        w->SetText(lowerTextId);
        lowerTextId = -1;
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetFont(0xc);
    } else if (kind == NAG_38) {
        panel->SetPosition(FVec2(centreX, centreY + halfHeight * -0.5f));
        panel->SetSize(FVec2(size.x, size.y / 2.45f));
        frame[FRAME_BOTTOM]->SetPosition(FVec2(centreX, centreY - 10.0f));
        titleText->SetPosition(FVec2(centreX, centreY - 190.0f));
        text->SetPosition(FVec2(centreX, centreY - 120.0f));
        closeButton->SetPosition(FVec2(centreX + halfWidth, centreY - halfHeight + 30.0f));
        pictures[0]->SetImage((Hud::Image)0x164);
    } else {
        panel->SetPosition(panelPosition);
        panel->SetSize(size);
        frame[FRAME_BOTTOM]->SetPosition(FVec2(centreX, centreY + (halfHeight - 10.0f)));
        titleText->SetPosition(FVec2(centreX, centreY - 220.0f));
        text->SetPosition(FVec2(centreX, centreY - 150.0f));
        closeButton->SetPosition(FVec2(centreX + halfWidth - 25.0f, centreY - halfHeight + 25.0f));
    }

    if (kind == NAG_ADVERT) {
        texture = GameConfig::GetAdvertTexture();
        titleText->SetText(((const AdvertText*)GameConfig::GetAdvert())->title);
        text->SetText(((const AdvertText*)GameConfig::GetAdvert())->text);
        if (((const AdvertText*)GameConfig::GetAdvert())->url[0]) {
            buttonImages[0]->SetVisible(false);
            buttons[0]->SetVisible(false);
        }
    } else {
        switch (kind) {
            case NAG_STICKER_GROUP_COMPLETED:
                switch (g_menuColours.latestGroupCompleted) {
                    case 0: text->SetText(0x1f4); break;
                    case 1: text->SetText(0x24d); break;
                    case 2: text->SetText(0x2b0); break;
                    case 3: text->SetText(0x2b1); break;
                }
                lowerText->SetText(lowerTextId);
                break;
            case NAG_PACK_FOOTBALLER:
            case NAG_PACK_HORSE_RIDER:
            case NAG_PACK_CROC: {
                switch (kind) {
                    case NAG_PACK_FOOTBALLER:
                        sprintf(textString, GetLoc(textId, Resource::GetLocale()), GetLoc(0x100, Resource::GetLocale()));
                        break;
                    case NAG_PACK_HORSE_RIDER:
                        sprintf(textString, GetLoc(textId, Resource::GetLocale()), GetLoc(0xfe, Resource::GetLocale()));
                        break;
                    case NAG_PACK_CROC:
                        sprintf(textString, GetLoc(textId, Resource::GetLocale()), GetLoc(0x105, Resource::GetLocale()));
                        break;
                }
                text->SetText(textString);
                /* Ordinary stickers that are missing, up to a set. */
                u32 missing = AppMain::g_playerState.stateStats[~STAT_SPECIAL_STICKERS] - AppMain::g_playerState.stateStats[~STAT_ALL_STICKERS] + 64;
                if (missing > 4)
                    missing = 4;
                if (missing == 0) {
                    if (kind == NAG_PACK_FOOTBALLER)
                        strcpy(lowerTextString, GetLoc(0x2c4, Resource::GetLocale()));
                    else
                        strcpy(lowerTextString, GetLoc(0x2c2, Resource::GetLocale()));
                } else if (missing == 1) {
                    if (kind == NAG_PACK_FOOTBALLER)
                        strcpy(lowerTextString, GetLoc(0x2cc, Resource::GetLocale()));
                    else
                        strcpy(lowerTextString, GetLoc(0x2ce, Resource::GetLocale()));
                } else {
                    AppMain::FormatKNumberString(missing, numberString);
                    sprintf(lowerTextString, GetLoc(lowerTextId, Resource::GetLocale()), numberString);
                }
                lowerText->SetText(lowerTextString);
                break;
            }
            default:
                text->SetText(textId);
                lowerText->SetText(lowerTextId);
                break;
        }
        titleText->SetText(titleId);
    }
    if (kind == NAG_WHATS_NEW || kind == NAG_BEATEN_ODDSOCK)
        FitToText(buttons[0]);
    if (kind == NAG_BEAT_ODDSOCK) {
        AppMain::FormatKNumberString(AppMain::g_playerState.bestStats[24].i, numberString);
        snprintf(textString, sizeof textString, GetLoc(0x276, Resource::GetLocale()), numberString);
        lowerText->SetText(textString);
    }
    if (kind == NAG_VOUCHER) {
        u32 voucher = AppMain::g_VoucherIdx;
        lowerText->SetText(AppMain::g_playerState.vouchers[voucher]);
        buttons[0]->SetText("Log-in Now");
        snprintf(texturePath, sizeof texturePath, "%s", kStickerGroupTextures[voucher]);
    }
    if (kind == NAG_MEGA_CHEST) {
        snprintf(texturePath, sizeof texturePath, "%s", "-");
        picture->SetImage((Hud::Image)0xc2);
    }
    if (kind == NAG_STICKER_GROUP_STARTED || kind == NAG_STICKER_GROUP_COMPLETED)
        titleText->SetFont(6);
    for (int i = 0; i < FRAME_PARTS; i++)
        frame[i]->SetVisible(false);
    unknownF20 = false;
    wobble = 0;
    if (hasText == true)
        FitToText(buttons[0]);
}

void NagPage::OnBeginEnter() {
    box = PopAnim();
    shadeAnim = PopAnim();
    shade->SetVisible(true);
    shade->colour = 0;
    panel->SetScale(box.scale);
    titleText->SetScale(box.scale);
    text->SetScale(box.scale);
    lowerText->SetScale(box.scale);
    closeButton->SetScale(box.scale);
    for (int i = 0; i < FRAME_PARTS; i++) {
        frame[i]->SetScale(box.scale);
        frame[i]->SetVisible(false);
    }
    timeShown = 0;
    panel->SetVisible(false);
    titleText->SetVisible(false);
    text->SetVisible(false);
    lowerText->SetVisible(false);
    closeButton->SetVisible(false);
    pictures[0]->SetVisible(false);
    pictures[1]->SetVisible(false);
    pictures[2]->SetVisible(false);
    pictures[3]->SetVisible(false);
    boxes[0]->SetVisible(false);
    boxes[1]->SetVisible(false);
    extraText->SetVisible(false);
    if (buttonCount >= 1) {
        buttonImages[0]->SetScale(box.scale);
        buttons[0]->SetScale(box.scale);
        buttonImages[0]->SetVisible(false);
        buttons[0]->SetVisible(false);
        buttonImages[1]->SetVisible(false);
        buttons[1]->SetVisible(false);
        if (buttonCount == 2) {
            buttonImages[1]->SetScale(box.scale / 1.3f);
            buttons[1]->SetScale(box.scale);
        }
    }
    shown = false;
    textureRequested = false;
    unknown74 = 0;
    if (kind == NAG_38)
        pictures[0]->SetScale(box.scale);
    if (kind == NAG_42) {
        pictures[0]->SetScale(box.scale);
        pictures[1]->SetScale(box.scale);
        pictures[2]->SetScale(box.scale);
        pictures[3]->SetScale(box.scale);
    }
    if (missions.skipRequested)
        missions.skipRequested = false;
    if (kind == NAG_ADVERT) {
        const AdvertText* advert = (const AdvertText*)GameConfig::GetAdvert();
        if (advert) {
            AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Game");
            AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
            AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Advert", "Seen", advert->title, 1);
        }
    }
    if (kind == NAG_58) {
        pictures[0]->SetScale(box.scale);
        pictures[1]->SetScale(box.scale);
        pictures[2]->SetScale(box.scale);
        pictures[3]->SetScale(box.scale);
        boxes[0]->SetScale(box.scale);
        boxes[1]->SetScale(box.scale);
    }
}

void NagPage::OnBeginExit() {
    box.phase = PopAnim::SHRINK;
    box.speed = 2.4f;
    PlaySound(2);
    if (kind >= NAG_MISSION_1 && kind <= NAG_MISSION_3) {
        missions.stateTime = 0;
        missions.SetVisible(false);
    }
}

void NagPage::OnFinishExit() {
    panel->SetVisible(false);
    shade->SetVisible(false);
    titleText->SetVisible(false);
    text->SetVisible(false);
    lowerText->SetVisible(false);
    picture->SetVisible(false);
    picture->SetScale(0);
    picture->SetImage((Hud::Image)0);
    if (kind == NAG_ADVERT) {
        GameConfig::ReleaseAdvert();
    } else if (texture) {
        delete texture;
        texture = 0;
    }
    if (buttonCount >= 1) {
        buttonImages[0]->SetVisible(false);
        buttons[0]->SetVisible(false);
        if (buttonCount == 2) {
            buttonImages[1]->SetVisible(false);
            buttons[1]->SetVisible(false);
        }
    }
    closeButton->SetVisible(false);
    active = false;
}

/** From 0 to 1 while something grows from a quarter to three quarters of its size. */
static inline float GetFade(float scale) {
    float fade = (scale - 0.25f) * 2.0f;
    if (fade > 1.0f)
        fade = 1.0f;
    else if (fade < 0)
        fade = 0;
    return fade;
}

/** The copy byte by byte is how the original must have done it: the compiler reads the pressed widget again after it. */
static inline void ColourButton(Page* page, Widget* button) {
    memcpy(&button->colour, &(page->pressedWidget == button ? Colour(COLOUR_PINK) : Colour(COLOUR_SPECIAL)), sizeof(button->colour));
}

int NagPage::OnUpdate(float deltaTime) {
    if (closeNext) {
        closeNext = false;
        Flush(false, 1);
    }
    if (!active)
        return 1;
    timeShown += deltaTime;
    if (closesItself && timeShown >= duration)
        Flush(false, 1);
    ColourButton(this, buttons[0]);
    ColourButton(this, buttons[1]);
    if (shown) {
        if (textureRequested && textureChanged && texture) {
            textureChanged = false;
            SetTexture(picture, texture);
        }
        if (kind >= NAG_MISSION_1 && kind <= NAG_MISSION_3)
            missions.OnUpdate(deltaTime);
        box.Update(deltaTime * 2.0f);
        picture->SetScale(box.scale);
        panel->SetScale(box.scale);
        titleText->SetScale(box.scale);
        text->SetScale(box.scale);
        lowerText->SetScale(box.scale);
        for (int i = 0; i < FRAME_PARTS; i++)
            frame[i]->SetScale(box.scale);
        if (kind == NAG_DOUBLE_BUBBLE) {
            if (priceFadesIn) {
                priceAlpha += deltaTime * 2.0f;
                if (priceAlpha > 1.0f) {
                    priceAlpha = 1.0f;
                    priceFadesIn = false;
                }
            } else {
                priceAlpha -= deltaTime * 2.0f;
                if (priceAlpha < 0) {
                    priceAlpha = 0;
                    priceFadesIn = true;
                    if (showsPrice) {
                        buttons[0]->SetText(buttonTextId);
                        showsPrice = false;
                    } else {
                        buttons[0]->SetText(priceString);
                        showsPrice = true;
                    }
                }
            }
            buttons[0]->textColour = ((int)(priceAlpha * 255.0f) << 24) | 0xffffff;
        }
        if (kind >= NAG_MISSION_1 && kind <= NAG_MISSION_3) {
            frame[2]->SetPosition(FVec2(centreX, centreY - (halfHeight - 38.0f) * box.scale));
            frame[4]->SetPosition(FVec2(centreX - (halfWidth - 10.0f) * box.scale, centreY - box.scale * 196.0f));
            frame[5]->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * box.scale, centreY - box.scale * 196.0f));
            frame[6]->SetPosition(FVec2(centreX - (halfWidth - 10.0f) * box.scale, centreY - box.scale * 103.0f));
            frame[7]->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * box.scale, centreY - box.scale * 103.0f));
            frame[8]->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * box.scale, centreY - box.scale * 252.0f));
            frame[9]->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * box.scale, centreY - box.scale * 252.0f));
            frame[10]->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * box.scale, centreY - box.scale * 48.0f));
            frame[11]->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * box.scale, centreY - box.scale * 48.0f));
            frame[3]->SetPosition(FVec2(centreX, (centreY - 38.0f) * box.scale));
            closeButton->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * box.scale, centreY - box.scale * (halfHeight - 35.0f)));
            titleText->SetPosition(FVec2(centreX, centreY + box.scale * -190.0f));
            text->SetPosition(FVec2(centreX, centreY + box.scale * -120.0f));
        } else if (kind == NAG_38) {
            frame[2]->SetPosition(FVec2(centreX, centreY - (halfHeight - 38.0f) * box.scale));
            frame[4]->SetPosition(FVec2(centreX - (halfWidth - 10.0f) * box.scale, centreY - box.scale * 196.0f));
            frame[5]->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * box.scale, centreY - box.scale * 196.0f));
            frame[6]->SetPosition(FVec2(centreX - (halfWidth - 10.0f) * box.scale, centreY - box.scale * 103.0f));
            frame[7]->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * box.scale, centreY - box.scale * 103.0f));
            frame[8]->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * box.scale, centreY - box.scale * 252.0f));
            frame[9]->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * box.scale, centreY - box.scale * 252.0f));
            frame[10]->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * box.scale, centreY - box.scale * 48.0f));
            frame[11]->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * box.scale, centreY - box.scale * 48.0f));
            frame[3]->SetPosition(FVec2(centreX, (centreY - 38.0f) * box.scale));
            closeButton->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * box.scale, centreY - box.scale * (halfHeight - 35.0f)));
            titleText->SetPosition(FVec2(centreX, centreY + box.scale * -205.0f));
            text->SetPosition(FVec2(centreX, centreY + box.scale * -135.0f));
            pictures[0]->SetPosition(FVec2(centreX * box.scale, centreY + box.scale * -75.0f));
        } else {
            frame[8]->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * box.scale, centreY - box.scale * (halfHeight - 20.0f)));
            frame[9]->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * box.scale, centreY - box.scale * (halfHeight - 20.0f)));
            frame[10]->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * box.scale, centreY + box.scale * (halfHeight - 20.0f)));
            frame[11]->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * box.scale, centreY + box.scale * (halfHeight - 20.0f)));
            frame[2]->SetPosition(FVec2(centreX, centreY - (halfHeight - 10.0f) * box.scale));
            frame[0]->SetPosition(FVec2(centreX - (halfWidth - 10.0f) * box.scale, centreY - 2.0f));
            frame[1]->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * box.scale, centreY - 2.0f));
            frame[3]->SetPosition(FVec2(centreX, centreY + (halfHeight - 10.0f) * box.scale));
            closeButton->SetPosition(FVec2(centreX + (halfWidth - 25.0f) * box.scale, centreY - box.scale * (halfHeight - 25.0f)));
            if (kind == NAG_LEGAL) {
                titleText->SetPosition(FVec2(centreX, centreY + box.scale * -220.0f));
                text->SetPosition(FVec2(centreX, centreY));
            } else {
                titleText->SetPosition(FVec2(centreX, centreY + box.scale * -220.0f));
                text->SetPosition(FVec2(centreX, centreY + box.scale * -150.0f));
            }
        }
        if (kind == NAG_58) {
            wobble += 0.1f;
            float grow = sinf(wobble) * 0.25f;
            if (grow < 0)
                grow = -grow;
            grow += 1.0f;
            pictures[0]->SetScale(box.scale);
            pictures[1]->SetScale(box.scale);
            pictures[2]->SetScale(grow * box.scale);
            pictures[3]->SetScale(grow * box.scale);
            boxes[0]->SetScale(box.scale);
            boxes[1]->SetScale(box.scale);
        }
        panel->colour = ((int)(GetFade(box.scale) * 255.0f) << 24) | 0xffffff;
        if (buttonCount >= 1) {
            buttonImages[0]->SetScale(box.scale / 1.5f);
            buttons[0]->SetScale(box.scale / 1.5f);
            if (kind >= NAG_LBP3 && kind <= NAG_LBP3_LAST) {
                buttons[0]->SetScale(box.scale * 0.7f);
                buttons[1]->SetScale(box.scale * 0.7f);
            } else if (buttonCount == 2) {
                buttonImages[0]->SetScale(box.scale);
                buttons[0]->SetScale(box.scale * 0.6f);
                buttonImages[1]->SetScale(box.scale * 0.4f);
                buttons[1]->SetScale(box.scale * 0.6f);
            }
            lowerText->SetPosition(FVec2(centreX, centreY + box.scale * 170.0f));
        } else {
            lowerText->SetPosition(FVec2(centreX, centreY + box.scale * 220.0f));
        }
        if (kind == NAG_38)
            pictures[0]->SetScale(box.scale);
        if (kind == NAG_42) {
            pictures[0]->SetScale(box.scale);
            pictures[1]->SetScale(box.scale);
            pictures[2]->SetScale(box.scale);
            pictures[3]->SetScale(box.scale);
        }
        closeButton->SetScale(box.scale);
    } else {
        shadeAnim.Update(deltaTime * 2.0f);
        int alpha = (u8)(GetFade(shadeAnim.scale) * 255.0f);
        shade->colour = (int)(alpha / 1.5f) << 24;
        if (shadeAnim.phase == PopAnim::DONE) {
            if (kind != NAG_ADVERT) {
                if (strlen(texturePath) <= 4) {
                    ActivateNag();
                    shown = true;
                    return 0;
                }
                if (!textureRequested) {
                    texture = Resource::LoadTexture(texturePath, false, false);
                    textureRequested = true;
                }
            }
            if (texture) {
                picture->SetVisible(false);
                picture->SetScale(0);
                SetTexture(picture, texture);
                ActivateNag();
                shown = true;
            }
        }
    }
    return 1;
}

/** Leaves for the shop, with something to open there. */
static inline void GoToShop() {
    Flush(false, 0);
    Flush(false, 1);
    AppMain::g_playerState.SaveState();
    AppMain::RequestScreen(AppMain::g_pFrontEnd);
}
static inline void GoToStickerBook() {
    Flush(false, 0);
    Flush(false, 1);
    AppMain::RequestScreen(AppMain::g_pStickerBook);
}

void NagPage::OnRelease(Widget* widget) {
    if (closeButton == widget) {
        openCostumes = false;
        openUpgrades = false;
        openBubbles = false;
        openBoosts = false;
        if (kind == NAG_ADVERT) {
            const AdvertText* advert = (const AdvertText*)GameConfig::GetAdvert();
            if (advert) {
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Game");
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
                AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Advert", "Cancel", advert->title, (int)(timeShown * 1000.0f));
            }
        }
        PopPage(1, false);
    }
    if (buttons[1] == widget) {
        if (kind == NAG_ANALYTICS) {
            PopPage(1, false);
            AppMain::g_playerState.progress |= 1 << 10;
            if (AppMain::g_playerState.progress & 1 << 14)
                AppMain::g_playerState.progress -= 1 << 14;
            AppMain::g_analytics.Enable(true);
            AppMain::g_playerState.dirty = true;
        } else if (kind == NAG_LEGAL) {
            Resource::OpenURL("http://us.playstation.com/support/terms/mobile.htm");
        } else if (kind >= NAG_LBP3 && kind < NAG_LBP3_LAST) {
            kind++;
            RefreshNagPage();
        } else if (kind != NAG_VOUCHER) {
            PopPage(1, false);
        }
    }
    if (buttons[0] == widget) {
        if (kind == NAG_LEGAL)
            goto legal;
        if (kind >= NAG_LBP3 && kind <= NAG_LBP3_LAST)
            PopPage(1, false);
        switch (kind) {
            case NAG_LEGAL:
            legal:
                Resource::OpenURL("http://us.playstation.com/support/privacypolicy/mobile.htm");
                break;
            case NAG_ANALYTICS:
                AppMain::g_playerState.progress |= 1 << 14 | 1 << 10;
                AppMain::g_analytics.Enable(false);
                AppMain::g_playerState.dirty = true;
                break;
            case NAG_5:
                GoToShop();
                break;
            case NAG_NEW_COSTUME:
            case NAG_BEATEN_ODDSOCK:
                openCostumes = true;
                GoToShop();
                break;
            case NAG_FACEBOOK:
                Resource::FacebookLogin(!(AppMain::g_playerState.progress & 1 << 16));
                closeNext = true;
                break;
            case NAG_UPGRADES:
                openUpgrades = true;
                GoToShop();
                break;
            case NAG_STICKERS:
                AppMain::g_playerState.progress |= 1 << 3;
                AppMain::g_playerState.dirty = true;
                GoToStickerBook();
                break;
            case NAG_STICKER_GROUP_STARTED:
            case NAG_STICKER_GROUP_COMPLETED:
                GoToStickerBook();
                break;
            case NAG_FACEBOOK_LOGIN:
                Resource::FacebookLogin(!(AppMain::g_playerState.progress & 1 << 16));
                closeNext = true;
                break;
            case NAG_MORE_BUBBLES_FACEBOOK:
                openBubbles = true;
                break;
            case NAG_DOUBLE_BUBBLE:
                Flush(false, 1);
                if (Resource::IapRequestPurchase(Resource::IapFindProduct(AppMain::kProductDoubleBubbleString)) == true) {
                    purchase.bubbles = -1;
                    purchase.oldHearts = 0;
                    purchase.hearts = 0;
                    purchase.specialImage = -1;
                    purchase.special = -1;
                    purchase.spinnerImage->SetImage((Hud::Image)0xa9);
                    purchase.productId = AppMain::kProductDoubleBubbleString;
                    purchase.SetBubbleHeartsStrImg(-1, 0xb4, (Hud::Image)0xa9, (Hud::Image)0);
                    PushPage(&purchase, 0, true);
                    AppMain::g_playerState.stats[94] = 0;
                    AppMain::g_playerState.dirty = true;
                }
                break;
            case NAG_BOOSTS:
                openBoosts = true;
                GoToShop();
                break;
            case NAG_FACEBOOK_SHARE:
                Flush(false, 1);
                Resource::FacebookRequestPublishPermissions();
                AppMain::g_playerState.progress |= 1 << 16;
                AppMain::g_playerState.dirty = true;
                break;
            case NAG_OPTIONS:
                Flush(false, 1);
                options.firstItemX = 5.0f;
                PushPage(&options, 0, false);
                break;
            case NAG_VOUCHER:
                if (Resource::IsInternetAvailable() == true) {
                    /* The code has three parts of four letters each. */
                    char code1[5], code2[5], code3[5];
                    char url[0x100];
                    const char* voucher = AppMain::g_playerState.vouchers[AppMain::g_VoucherIdx];
                    memcpy(code1, voucher, 4);
                    memcpy(code2, voucher + 5, 4);
                    memcpy(code3, voucher + 10, 4);
                    code1[4] = 0;
                    code2[4] = 0;
                    code3[4] = 0;
                    sprintf(url, "https://account.sonyentertainmentnetwork.com/liquid/cam/account/giftcard/redeem-gift-card-flow.action?voucherCode1=%s&voucherCode2=%s&voucherCode3=%s", code1, code2, code3);
                    Resource::OpenURL(url);
                } else {
                    Resource::ShowSystemNoInternet();
                }
                break;
            case NAG_MEGA_CHEST:
                openBoosts = true;
                GoToShop();
                break;
            case NAG_FACEBOOK_REWARDS:
                Resource::FacebookLogin(!(AppMain::g_playerState.progress & 1 << 16));
                closeNext = true;
                break;
            case NAG_44:
                openBoosts = true;
                GoToShop();
                break;
            case NAG_LBP3:
                Resource::OpenURL("http://uk.playstation.com/home/news/articles/detail/item747995/LittleBigPlanet-3-Meet-Sackboy/?smcid=sceapp_rsr_sb");
                break;
            case NAG_LBP3 + 1:
                Resource::OpenURL("http://uk.playstation.com/home/news/articles/detail/item712046/LittleBigPlanet-3-Introducing-your-heroes/?smcid=sceapp_rsr_gang");
                break;
            case NAG_LBP3 + 2:
                Resource::OpenURL("http://uk.playstation.com/ps4/games/detail/item711974/LittleBigPlanet%E2%84%A2-3/?smcid=sceapp_rsr_lbp");
                break;
            case NAG_LBP3 + 3:
                GoToStickerBook();
                break;
            case NAG_LBP3_LAST:
                Resource::OpenURL("https://secure.eu.playstation.com/registration/sign-up/?showInterests=true&sub_source=RSR_APP&interests=FAMILY&smcid=sceapp_rsr_email");
                break;
            case NAG_WHATS_NEW:
                GoToShop();
                break;
            case NAG_FREE_BOOSTS:
            case NAG_AUTO_SHIELD:
            case NAG_PACK_FOOTBALLER:
            case NAG_PACK_HORSE_RIDER:
            case NAG_PACK_CROC:
                openPacks = true;
                GoToShop();
                break;
            case NAG_58:
                closeNext = true;
                PopPage(1, false);
                break;
            case NAG_ADVERT: {
                Flush(false, 1);
                const AdvertText* advert = (const AdvertText*)GameConfig::GetAdvert();
                if (advert && advert->url[0]) {
                    Resource::OpenURL(advert->url);
                    AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Game");
                    AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
                    AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Advert", "Click", advert->title, (int)(timeShown * 1000.0f));
                }
                break;
            }
        }
    }
    if (kind >= NAG_MISSION_1 && kind <= NAG_MISSION_3) {
        Flush(false, 1);
        missions.OnRelease(widget);
    }
}

/** Shows the next page of an announcement. */
void NagPage::RefreshNagPage() {
    textureChanged = true;
    switch (kind) {
        case NAG_LBP3 + 1:
            titleText->SetText(0x257);
            text->SetText(0x258);
            lowerText->SetText(0x259);
            break;
        case NAG_LBP3 + 2:
            titleText->SetText(0x25a);
            text->SetText(0x25b);
            lowerText->SetText(0x25c);
            break;
        case NAG_LBP3 + 3:
            titleText->SetText(0x25d);
            text->SetText(0x25e);
            lowerText->SetText(0x25f);
            buttons[0]->SetText(0x263);
            FitToText(buttons[0]);
            break;
        case NAG_LBP3_LAST:
            titleText->SetText(0x260);
            text->SetText(0x261);
            lowerText->SetText(0x262);
            buttons[0]->SetText(0x252);
            FitToText(buttons[0]);
            buttons[1]->SetVisible(false);
            break;
    }
    picture->SetImage((Hud::Image)0);
    textureRequested = false;
    if (texture) {
        delete texture;
        texture = 0;
    }
    if (kind >= NAG_LBP3 && kind <= NAG_LBP3_LAST) {
        snprintf(texturePath, sizeof texturePath, "%s", kNagTextures[kind]);
        texture = Resource::LoadTexture(texturePath, false, false);
        textureRequested = true;
    }
}

/** Lets a mission be skipped here, or takes the button away. */
static inline void ShowMissionSkip(MissionWidgets& missions, int mission, bool show) {
    Widget* w = missions.challenges[mission].skipButton.widget;
    w->SetEnabled(show);
    w->SetFlag(WIDGET_TOUCH_BOX);
    missions.challenges[mission].skipButton.widget->SetVisible(show);
    missions.challenges[mission].skipImage.widget->SetVisible(show);
}

/** Shows everything that this kind of box has. */
void NagPage::ActivateNag() {
    if (kind == NAG_MISSION_1) {
        missions.titleLine.widget->SetVisible(true);
        missions.titleText.widget->SetVisible(true);
        missions.OnBeginEnter(missions.showFinished);
        ShowMissionSkip(missions, 0, true);
        ShowMissionSkip(missions, 1, false);
        ShowMissionSkip(missions, 2, false);
        missions.OnBeginEnter(0);
    } else if (kind == NAG_MISSION_2) {
        missions.titleLine.widget->SetVisible(true);
        missions.titleText.widget->SetVisible(true);
        missions.OnBeginEnter(missions.showFinished);
        ShowMissionSkip(missions, 0, false);
        ShowMissionSkip(missions, 1, true);
        ShowMissionSkip(missions, 2, false);
        missions.OnBeginEnter(0);
    } else if (kind == NAG_MISSION_3) {
        missions.titleLine.widget->SetVisible(true);
        missions.titleText.widget->SetVisible(true);
        missions.OnBeginEnter(missions.showFinished);
        ShowMissionSkip(missions, 0, false);
        ShowMissionSkip(missions, 1, false);
        ShowMissionSkip(missions, 2, true);
        missions.OnBeginEnter(0);
    }
    if (buttonCount > 0) {
        buttons[0]->textColour = COLOUR_WHITE;
        buttonImages[0]->SetScale(box.scale);
        buttons[0]->SetScale(box.scale);
        buttonImages[0]->SetVisible(true);
        buttons[0]->SetVisible(true);
        if (buttonCount == 2) {
            buttonImages[1]->SetScale(box.scale / 1.3f);
            buttons[1]->SetScale(box.scale);
            buttonImages[1]->SetVisible(true);
            buttons[1]->SetVisible(true);
        }
        if (!(AppMain::g_playerState.progress & 1 << 15) && kind == NAG_WHATS_NEW)
            buttons[0]->SetVisible(false);
    }
    picture->SetScale(box.scale);
    picture->SetVisible(true);
    if (!closesItself && kind != NAG_58) {
        closeButton->SetScale(box.scale);
        closeButton->SetVisible(true);
        closeButton->SetEnabled(true);
    }
    panel->colour = 0xffffff;
    panel->SetVisible(true);
    titleText->SetVisible(true);
    text->SetVisible(true);
    lowerText->SetVisible(true);
    if (kind == NAG_38) {
        pictures[0]->SetScale(box.scale);
        pictures[0]->SetVisible(true);
    }
    if (kind == NAG_42) {
        pictures[0]->SetScale(box.scale);
        pictures[1]->SetScale(box.scale);
        pictures[2]->SetScale(box.scale);
        pictures[3]->SetScale(box.scale);
        pictures[0]->SetVisible(true);
        pictures[1]->SetVisible(true);
        pictures[2]->SetVisible(true);
        pictures[3]->SetVisible(true);
    }
    for (int i = 0; i < FRAME_PARTS; i++)
        frame[i]->SetVisible(true);
    if (kind >= NAG_MISSION_1 && kind <= NAG_MISSION_3 || kind == NAG_38) {
        frame[FRAME_LEFT]->SetVisible(false);
        frame[FRAME_RIGHT]->SetVisible(false);
    } else {
        frame[4]->SetVisible(false);
        frame[5]->SetVisible(false);
        frame[6]->SetVisible(false);
        frame[7]->SetVisible(false);
    }
    PlaySound(0);
    if (kind == NAG_ANALYTICS) {
        closeButton->SetVisible(false);
        buttons[1]->SetText(-1);
    }
    if (kind == NAG_58) {
        for (int i = 0; i < 4; i++) {
            Widget* w = pictures[i];
            w->SetScale(box.scale);
            w->SetVisible(true);
        }
        for (int i = 0; i < 2; i++) {
            Widget* w = boxes[i];
            w->SetScale(box.scale);
            w->SetVisible(true);
        }
    }
}

}
