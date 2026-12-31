/* The start of the app, step by step, and the announcements. In the original this is a part of AppMain.cpp; it is a file of its own because it needs the
 * classes of all screens. */
#include "AppMainInline.h"
#include "AsyncFile.h"
#include "FreeTypeFont.h"
#include "Hud.h"
#include "MenuNagPage.h"
#include "Particle.h"
#include "Poppit.h"
#include "Settings.h"
#include "StickerBook.h"
#include "Tether.h"
#include "Texture.h"

bool AudioStopMusic();
namespace AsyncFile { void Init(); }
namespace AudioFX { void Load(ID group); }
namespace Resource {
void PerformInitialLogins();
u64 GetTime();
float GetTimeInSeconds(u64 time);
Font* LoadFont(const char* name);
Texture* LoadAtlas(const char* path);
Texture* LoadTexture(const char* path, bool unknown1, bool unknown2);
GenericModel* LoadModel(const char* name, bool plainTexture, bool bumpMapped, bool alwaysReflect, AsyncFile::Priority priority);
}

namespace AppMain {
extern Texture *g_pParticleTex, *g_pHudTex0, *g_pRefractTex, *g_pLoadingBackTex, *g_pSplashTex;
extern u64 g_splashTimeRef;

void InitGraphics();
void EndTransition();
void SetupNotifications();

/** The effects of the particles, by number. */
static const char* s_effectNames[] = {
    "bubblescoreblue", "bubblescorered", "bubblescoreyellowdouble", "bubblescorebluedouble",
    "bubblescorereddouble", "redbubble_appear", "rain", "smoke", "bubblepop", "bubblesmoke",
    "bubblesmokemedium", "bubblesmokelarge", "missilefire", "missilesmoke", "jetpack_smoke01",
    "jetpack_smoke02", "jetpack_smoke03", "jetpack_smoke04", "jetpack_smoke05", "jetpack_smoke06",
    "jetpackfire", "spark", "explode", "explodebits", "vehicleexplode", "vehicleexplodebits",
    "sticker_twinkle", "snow", "snowintro"
};

/** One step of the start of the app, with step 0 first. True when all is ready.
 *  The logos stay for two seconds each. */
bool InitialiseStep(int& step) {
    if (step == 0) {
        /* The 2D parts are laid out for a screen that is about 640 high. */
        int height = Resource::GetScreenHeight();
        g_resolutionScalar = 1.0f;
        if (height <= 320)
            g_resolutionScalar = 2.0f;
        else if (height <= 500)
            g_resolutionScalar = 1.5f;
        else if (height <= 600)
            g_resolutionScalar = 1.25f;
        else if (height > 800 && height <= 1200)
            g_resolutionScalar = 0.75f;
        else if (height > 1200)
            g_resolutionScalar = 0.5f;
        g_resolutionScalarRecip = 1.0f / g_resolutionScalar;
        AsyncFile::Init();
        g_bResourceReady = true;
        InitGraphics();
        g_pSplashTex = Resource::LoadTexture("Textures/scee", false, true);
        g_splashTimeRef = Resource::GetTime();
    }
    if (step == 1)
        Resource::PerformInitialLogins();
    if (step == 2) {
        g_pLoadingTex = Resource::LoadTexture("Textures/loading", false, false);
        g_pLoadingTex->SetWrapU(false);
        g_pLoadingTex->SetWrapV(false);
        g_pLoadingBackTex = Resource::LoadTexture("Textures/loading_world", false, false);
        g_pLoadingBackTex->SetWrapU(false);
        g_pLoadingBackTex->SetWrapV(false);
        g_pRefractTex = Resource::LoadTexture("Textures/refract", false, false);
        g_pRefractTex->SetWrapU(false);
        g_pRefractTex->SetWrapV(false);
        EndTransition();
    }
    if (step == 3) {
        /* ORIGINAL BEHAVIOR: both branches load the same fonts. */
        if (Resource::GetDevice() == 13 || Resource::GetDevice() == 14) {
            g_pFont[0] = Resource::LoadFont("Fonts/DefaultFont");
            g_pFont[1] = Resource::LoadFont("Fonts/FEFont");
        } else {
            g_pFont[0] = Resource::LoadFont("Fonts/DefaultFont");
            g_pFont[1] = Resource::LoadFont("Fonts/FEFont");
        }
        /* For each style, the files and their scales by region of the language. */
        g_pTrueTypeFont[0] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[1] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[2] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[3] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[4] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[5] = new FreeTypeFont("Crikey_tall", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_tall", "InsanBold", 1.0f, 0.65f, 0.65f, 0.5f, 0.575f, 1.0f, 0.75f);
        g_pTrueTypeFont[6] = new FreeTypeFont("Crikey_tall", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_tall", "InsanBold", 1.0f, 0.65f, 0.65f, 0.5f, 0.575f, 1.0f, 0.75f);
        g_pTrueTypeFont[7] = new FreeTypeFont("Crikey_tall", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_tall", "InsanBold", 1.0f, 0.65f, 0.65f, 0.5f, 0.575f, 1.0f, 0.75f);
        g_pTrueTypeFont[8] = new FreeTypeFont("Crikey_tall", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_tall", "InsanBold", 1.0f, 0.65f, 0.65f, 0.5f, 0.575f, 1.0f, 0.75f);
        g_pTrueTypeFont[9] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[10] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[11] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[12] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[13] = new FreeTypeFont("EigerdalsHeavy", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "GloberHeavy", "InsanBold", 1.0f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f);
        g_pTrueTypeFont[14] = new FreeTypeFont("Crikey_squat", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_squat", "InsanBold", 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 1.0f, 0.9f);
        g_pTrueTypeFont[15] = new FreeTypeFont("Crikey_squat", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_squat", "InsanBold", 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 1.0f, 0.9f);
        g_pTrueTypeFont[16] = new FreeTypeFont("Crikey_squat", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_squat", "InsanBold", 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 1.0f, 0.9f);
        g_pTrueTypeFont[17] = new FreeTypeFont("Crikey_squat", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_squat", "InsanBold", 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 1.0f, 0.9f);
        g_pTrueTypeFont[18] = new FreeTypeFont("Crikey_squat", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_squat", "InsanBold", 1.0f, 1.0f, 1.0f, 1.0f, 0.9f, 1.0f, 0.9f);
        g_pTrueTypeFont[19] = new FreeTypeFont("Crikey_squat", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Crikey_squat", "InsanBold", 1.0f, 1.25f, 1.25f, 1.0f, 1.25f, 1.0f, 1.3f);
        g_pTrueTypeFont[20] = new FreeTypeFont("Arial_rounded_bold", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Arial_rounded_bold", "InsanBold", 1.0f, 1.0f, 1.0f, 0.8f, 0.9f, 1.0f, 1.25f);
        g_pTrueTypeFont[21] = new FreeTypeFont("Arial_rounded_bold", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Arial_rounded_bold", "InsanBold", 1.0f, 1.0f, 1.0f, 0.8f, 0.9f, 1.0f, 1.25f);
        g_pTrueTypeFont[22] = new FreeTypeFont("Arial_rounded_bold", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Arial_rounded_bold", "InsanBold", 1.0f, 1.0f, 1.0f, 0.8f, 0.9f, 1.0f, 1.25f);
        g_pTrueTypeFont[23] = new FreeTypeFont("Arial_rounded_bold", "MYuenSemiBoldSimp", "MYuenSemiBoldTrad", "IwataUDGothic", "HyGothic", "Arial_rounded_bold", "InsanBold", 1.0f, 1.0f, 1.0f, 0.8f, 0.9f, 1.0f, 1.25f);
        g_pTrueTypeFont[24] = new FreeTypeFont("Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        g_pTrueTypeFont[25] = new FreeTypeFont("Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        g_pTrueTypeFont[26] = new FreeTypeFont("Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        g_pTrueTypeFont[27] = new FreeTypeFont("Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", "Crikey_tall", 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        g_pTrueTypeFont[28] = new FreeTypeFont("Arial_rounded_bold", "Arial_rounded_bold", "Arial_rounded_bold", "Arial_rounded_bold", "Arial_rounded_bold", "Arial_rounded_bold", "Arial_rounded_bold", 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        g_trueTypeFontSize[0] = 22;
        g_trueTypeFontSize[1] = 26;
        g_trueTypeFontSize[2] = 33;
        g_trueTypeFontSize[3] = 27;
        g_trueTypeFontSize[4] = 23;
        g_trueTypeFontSize[5] = 88;
        g_trueTypeFontSize[6] = 70;
        g_trueTypeFontSize[7] = 50;
        g_trueTypeFontSize[8] = 31;
        g_trueTypeFontSize[9] = 19;
        g_trueTypeFontSize[10] = 26;
        g_trueTypeFontSize[11] = 18;
        g_trueTypeFontSize[12] = 36;
        g_trueTypeFontSize[13] = 60;
        g_trueTypeFontSize[14] = 40;
        g_trueTypeFontSize[15] = 24;
        g_trueTypeFontSize[16] = 19;
        g_trueTypeFontSize[17] = 17;
        g_trueTypeFontSize[18] = 15;
        g_trueTypeFontSize[19] = 15;
        g_trueTypeFontSize[20] = 25;
        g_trueTypeFontSize[21] = 22;
        g_trueTypeFontSize[22] = 30;
        g_trueTypeFontSize[23] = 35;
        g_trueTypeFontSize[24] = 50;
        g_trueTypeFontSize[25] = 88;
        g_trueTypeFontSize[26] = 70;
        g_trueTypeFontSize[27] = 70;
        g_trueTypeFontSize[28] = 25;
    }
    if (step == 4) {
        g_pHudTex0 = Resource::LoadAtlas("Textures/share0");
        Hud::AddAtlas(g_pHudTex0);
        g_pHudTex0->SetWrapU(false);
        g_pHudTex0->SetWrapV(false);
    }
    if (step == 5) {
        if (!g_pPoppit)
            g_pPoppit = new Menu::Poppit(FVec2(200.0f, 200.0f), FVec2(300.0f, 300.0f), FVec2(544.0f, 16.0f), FVec2(400.0f, 608.0f));
        if (!g_pTether)
            g_pTether = new Tether(false);
        if (!g_pTetherTex) {
            g_pTetherTex = Resource::LoadTexture("Textures/tether", false, false);
            g_pTetherTex->SetWrapV(true);
        }
    }
    if (step == 6) {
        if (!g_pFrontEnd)
            g_pFrontEnd = new FrontEnd;
    }
    if (step == 7) {
        if (!g_pGame)
            g_pGame = new Game;
    }
    if (step == 8) {
        if (!g_pNagPage)
            g_pNagPage = new Menu::NagPage;
    }
    if (step == 9) {
        if (!g_pStickerBook)
            g_pStickerBook = new StickerBook;
    }
    if (step == 10) {
        if (Resource::GetTimeInSeconds(Resource::GetTime() - g_splashTimeRef) < 2.0f)
            return false;
        if (g_pSplashTex) {
            delete g_pSplashTex;
            g_pSplashTex = 0;
        }
        g_pSplashTex = Resource::LoadTexture("Textures/lbp", false, true);
        g_splashTimeRef = Resource::GetTime();
    }
    if (step == 11) {
        g_pParticle = new Particle::Manager(0x400, 0x400);
        g_pParticleTex = Resource::LoadAtlas("Textures/particle");
        g_pParticle->texture = g_pParticleTex;
        for (int i = 0; i < FONT_COUNT; i++)
            g_pParticle->CreateEffect(s_effectNames[i]);
        g_pParticle->UpdateDependencies();
    }
    if (step == 12) {
        AudioStopMusic();
        AudioFX::Load((AudioFX::ID)13);
    }
    if (step == 13) {
        if (g_playerState.progress & PROGRESS_MUSIC_OFF)
            SetMusicVolume(0.0f);
        if (g_playerState.progress & PROGRESS_SOUND_OFF)
            AudioManager::g_audioManager.SetMasterGain(0.0f);
        g_analytics.Enable(!(g_playerState.progress & PROGRESS_ANALYTICS_OFF));
        SetupNotifications();
    }
    if (step == 14)
        g_pLocator = Resource::LoadModel("Models/Props/prop182/model", false, true, GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    if (step == 15)
        GameConfig::RequestAdvertCatalog();
    if (step >= 16) {
        if (Resource::GetTimeInSeconds(Resource::GetTime() - g_splashTimeRef) < 2.0f)
            return false;
        return true;
    }
    step++;
    return false;
}

/** Opens an announcement by number, unless there is one or another page lies over the menu. The numbers are those of the texts
 *  and pictures: text, lower text, buttons, text of the first button with its picture, title and its picture.
 *  ORIGINAL BEHAVIOR: a number without texts of its own opens the page with those of the last announcement. */
bool ShowNag(int kind) {
    if (g_pNagPage->active || Menu::GetPage(1))
        return false;
    switch (kind) {
        case Menu::NAG_PACK_HORSE_RIDER:
        case Menu::NAG_PACK_CROC:
            g_pNagPage->Setup(kind, 660, 661, 1, true, 655, (Hud::Image)0, 659, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_ANALYTICS:
            g_pNagPage->Setup(Menu::NAG_ANALYTICS, 30, 33, 2, false, -1, (Hud::Image)53, 25, (Hud::Image)213, 0.0f);
            break;
        case Menu::NAG_MORE_BUBBLES:
            g_pNagPage->Setup(Menu::NAG_MORE_BUBBLES, 35, 36, 0, false, -1, (Hud::Image)0, 34, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_COSTUMES:
            g_pNagPage->Setup(Menu::NAG_COSTUMES, 37, 38, 0, false, -1, (Hud::Image)0, 178, (Hud::Image)0, 0.0f);
            break;
        case 4:
            g_pNagPage->Setup(4, 39, 40, 0, false, -1, (Hud::Image)0, 185, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_5:
            g_pNagPage->Setup(Menu::NAG_5, 42, -1, 1, true, 165, (Hud::Image)0, 41, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_SHIELD:
            g_pNagPage->Setup(Menu::NAG_SHIELD, -1, 44, 0, false, -1, (Hud::Image)0, 43, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_NEW_COSTUME:
            g_pNagPage->Setup(Menu::NAG_NEW_COSTUME, 46, -1, 1, true, 165, (Hud::Image)114, 178, (Hud::Image)0, 0.0f);
            break;
        case 8:
            g_pNagPage->Setup(8, -1, 48, 0, false, -1, (Hud::Image)0, 47, (Hud::Image)0, 0.0f);
            break;
        case 9:
            g_pNagPage->Setup(9, 76, 77, 0, false, -1, (Hud::Image)0, 75, (Hud::Image)0, 0.0f);
            break;
        case 10:
            g_pNagPage->Setup(10, -1, 50, 0, false, -1, (Hud::Image)0, 49, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_FACEBOOK:
            g_pNagPage->Setup(Menu::NAG_FACEBOOK, 52, -1, 1, true, 213, (Hud::Image)0, 51, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_MISSION_1:
            g_pNagPage->Setup(Menu::NAG_MISSION_1, 55, -1, 0, false, -1, (Hud::Image)0, 54, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_MISSION_2:
            g_pNagPage->Setup(Menu::NAG_MISSION_2, 55, -1, 0, false, -1, (Hud::Image)0, 54, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_MISSION_3:
            g_pNagPage->Setup(Menu::NAG_MISSION_3, 55, -1, 0, false, -1, (Hud::Image)0, 54, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_UPGRADES:
            g_pNagPage->Setup(Menu::NAG_UPGRADES, 59, -1, 1, true, 165, (Hud::Image)118, 185, (Hud::Image)0, 0.0f);
            break;
        case 16:
            g_pNagPage->Setup(16, 330, -1, 0, false, -1, (Hud::Image)0, 60, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_STICKERS:
            g_pNagPage->Setup(Menu::NAG_STICKERS, 62, -1, 1, true, 61, (Hud::Image)102, 60, (Hud::Image)0, 0.0f);
            AudioFX::Play((AudioFX::ID)12, 1.0f, 1.0f, false, false);
            break;
        case 18:
            g_pNagPage->Setup(18, 64, -1, 0, false, -1, (Hud::Image)0, 63, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_FACEBOOK_LOGIN:
            g_pNagPage->Setup(Menu::NAG_FACEBOOK_LOGIN, 65, -1, 1, true, 213, (Hud::Image)0, 51, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_DOUBLE_BUBBLE:
            g_pNagPage->Setup(Menu::NAG_DOUBLE_BUBBLE, 69, -1, 1, true, 358, (Hud::Image)163, 68, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_HEART_SALE:
            g_pNagPage->Setup(Menu::NAG_HEART_SALE, 72, 74, 1, true, 358, (Hud::Image)163, 71, (Hud::Image)0, 0.0f);
            break;
        case 24:
            g_pNagPage->Setup(24, 82, 83, 0, false, -1, (Hud::Image)0, 81, (Hud::Image)0, 0.0f);
            AudioFX::Play((AudioFX::ID)12, 1.0f, 1.0f, false, false);
            break;
        case 25:
            g_pNagPage->Setup(25, -1, 85, 0, false, -1, (Hud::Image)0, 84, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_FACEBOOK_SHARE:
            g_pNagPage->Setup(Menu::NAG_FACEBOOK_SHARE, 86, -1, 1, true, 213, (Hud::Image)0, 51, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_BOOSTS:
            g_pNagPage->Setup(Menu::NAG_BOOSTS, 89, 90, 1, false, -1, (Hud::Image)0, 88, (Hud::Image)0, 0.0f);
            break;
        case 28:
            g_pNagPage->Setup(28, 92, -1, 0, false, -1, (Hud::Image)0, 91, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_STICKER_GROUP_STARTED:
            g_pNagPage->Setup(Menu::NAG_STICKER_GROUP_STARTED, 32, 31, 1, true, 61, (Hud::Image)0, 94, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_STICKER_GROUP_COMPLETED:
            g_pNagPage->Setup(Menu::NAG_STICKER_GROUP_COMPLETED, 500, 501, 1, true, 61, (Hud::Image)0, 499, (Hud::Image)0, 0.0f);
            break;
        case 31:
            g_pNagPage->Setup(31, 99, 100, 0, false, -1, (Hud::Image)0, 278, (Hud::Image)0, 0.0f);
            AudioFX::Play((AudioFX::ID)12, 1.0f, 1.0f, false, false);
            break;
        case 32:
            g_pNagPage->Setup(32, 102, 103, 0, false, -1, (Hud::Image)0, 101, (Hud::Image)0, 0.0f);
            AudioFX::Play((AudioFX::ID)12, 1.0f, 1.0f, false, false);
            break;
        case 33:
            g_pNagPage->Setup(33, 104, 105, 0, false, -1, (Hud::Image)0, 101, (Hud::Image)0, 0.0f);
            AudioFX::Play((AudioFX::ID)12, 1.0f, 1.0f, false, false);
            break;
        case 34:
            g_pNagPage->Setup(34, 106, 107, 0, false, -1, (Hud::Image)0, 101, (Hud::Image)0, 0.0f);
            AudioFX::Play((AudioFX::ID)12, 1.0f, 1.0f, false, false);
            break;
        case 35:
            g_pNagPage->Setup(35, 108, 109, 0, false, -1, (Hud::Image)0, 101, (Hud::Image)0, 0.0f);
            AudioFX::Play((AudioFX::ID)12, 1.0f, 1.0f, false, false);
            break;
        case Menu::NAG_LEGAL:
            g_pNagPage->Setup(Menu::NAG_LEGAL, 78, 80, 2, true, 79, (Hud::Image)0, 158, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_OPTIONS:
            g_pNagPage->Setup(Menu::NAG_OPTIONS, 485, -1, 1, true, 212, (Hud::Image)0, 488, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_38:
            g_pNagPage->Setup(Menu::NAG_38, 492, -1, 0, false, -1, (Hud::Image)0, 491, (Hud::Image)0, 3.0f);
            break;
        case Menu::NAG_VOUCHER:
            g_pNagPage->Setup(Menu::NAG_VOUCHER, -1, 513, 1, true, 515, (Hud::Image)0, 511, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_MEGA_CHEST:
            g_pNagPage->Setup(Menu::NAG_MEGA_CHEST, 556, 557, 1, true, 526, (Hud::Image)0, 555, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_42:
            g_pNagPage->Setup(Menu::NAG_42, 566, 567, 0, true, -1, (Hud::Image)163, 565, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_FACEBOOK_REWARDS:
            g_pNagPage->Setup(Menu::NAG_FACEBOOK_REWARDS, 625, 626, 1, true, 213, (Hud::Image)0, 624, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_44:
            g_pNagPage->Setup(Menu::NAG_44, 665, 666, 1, true, 526, (Hud::Image)0, 664, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_LBP3:
            g_pNagPage->Setup(Menu::NAG_LBP3, 597, 598, 2, true, 593, (Hud::Image)0, 596, (Hud::Image)0, 0.0f);
            break;
        case 46:
            g_pNagPage->Setup(46, 600, 601, 2, true, 593, (Hud::Image)0, 599, (Hud::Image)0, 0.0f);
            break;
        case 47:
            g_pNagPage->Setup(47, 603, 604, 2, true, 593, (Hud::Image)0, 602, (Hud::Image)0, 0.0f);
            break;
        case 48:
            g_pNagPage->Setup(48, 606, 607, 2, true, 611, (Hud::Image)0, 605, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_LBP3_LAST:
            g_pNagPage->Setup(Menu::NAG_LBP3_LAST, 609, 610, 1, true, 594, (Hud::Image)0, 608, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_WHATS_NEW:
            g_pNagPage->Setup(Menu::NAG_WHATS_NEW, 721, 680, 0, false, 611, (Hud::Image)0, 679, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_FREE_BOOSTS:
            g_pNagPage->Setup(Menu::NAG_FREE_BOOSTS, 654, -1, 1, true, 655, (Hud::Image)0, 653, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_AUTO_SHIELD:
            g_pNagPage->Setup(Menu::NAG_AUTO_SHIELD, 651, 652, 1, true, 165, (Hud::Image)0, 650, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_PACK_FOOTBALLER:
            g_pNagPage->Setup(Menu::NAG_PACK_FOOTBALLER, 657, 658, 1, true, 655, (Hud::Image)0, 656, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_BEAT_ODDSOCK:
            g_pNagPage->Setup(Menu::NAG_BEAT_ODDSOCK, 629, 630, 0, true, -1, (Hud::Image)0, 628, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_BEATEN_ODDSOCK:
            g_pNagPage->Setup(Menu::NAG_BEATEN_ODDSOCK, 632, 633, 1, true, 655, (Hud::Image)0, 631, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_58:
            g_pNagPage->Setup(Menu::NAG_58, -1, -1, 1, true, 6, (Hud::Image)0, -1, (Hud::Image)0, 0.0f);
            break;
        case 59:
            g_pNagPage->Setup(59, 552, -1, 1, true, 213, (Hud::Image)0, 16, (Hud::Image)0, 0.0f);
            break;
        case Menu::NAG_ADVERT:
            g_timeSinceAdvert = 0.0f;
            g_pNagPage->Setup(Menu::NAG_ADVERT, -1, -1, 1, true, -1, (Hud::Image)0, -1, (Hud::Image)0, 0.0f);
            break;
    }
    Menu::PushPage(g_pNagPage, 1, true);
    return true;
}
}
