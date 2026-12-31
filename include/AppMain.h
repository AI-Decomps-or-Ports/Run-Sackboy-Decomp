#pragma once
#include "Game.h"
#include "PlayerState.h"
#include "types.h"

enum Chest { CHEST_0 };
enum ChestAwardType { CHEST_AWARD_0 };
enum ChestReward { CHEST_REWARD_0 };

class Analytics;
class Font;
class FreeTypeFont;
struct FrustumClip;
class ParamTable;
class PrimitiveBuffer;
class StickerBook;
class Tether;
class Texture;
class ToolTipManager;
namespace Menu { class NagPage; }
namespace Particle { class Manager; }

struct FrontEnd {
    UNKNOWN(0x0, 0x360c);
    bool costumeScreenActive;    /* 0x360c */
    bool customScreenActive;     /* 0x360d */

    void TriggerUpgradeOff();
    void TriggerChestOn(Chest chest);
    void TriggerChestOpen(ChestAwardType award);
    void TriggerChestOff();
    void TriggerChestConfetti(ChestAwardType award);
    void TriggerPrizeOn(ChestReward reward);
    void RefreshCostume();
};

struct AudioManager {
    static AudioManager g_audioManager;
    void Pause();
    void Resume();
    void Stop();
};

namespace Resource {
bool IapProductDataAvailable();
void IapRequestProductData();
int GetDeviceVariant();
bool SupportOpenGLES3();
}

void AudioPauseMusic();

namespace AppMain {
enum FontStyle { FONT_STYLE_0 };

extern Game* g_pGame;
extern FrontEnd* g_pFrontEnd;
extern PlayerState g_playerState;
extern Analytics g_analytics;
extern ToolTipManager g_ToolTipManager;
extern ParamTable g_paramTable;
extern StickerBook* g_pPoppit;
extern Tether* g_pTether;
extern Texture* g_pTetherTex;
extern Menu::NagPage* g_pNagPage;
extern PrimitiveBuffer* g_pPrimBuffer;
extern Particle::Manager* g_pParticle;
extern Texture *g_pFrameBuffer, *g_pShadowBuffer, *g_pCopyBuffer;
extern Font* g_pFont[];
extern FreeTypeFont* g_pTrueTypeFont[];
extern int g_trueTypeFontSize[];
extern const char* g_nagProduct;

extern bool g_bPerformanceWarning, g_bPerformanceWarningTripped, g_sfxOn, g_bUsedHeart, m_EnableIAPChecking;
extern bool g_bBackCanQuit, g_bCanShowAdvert, g_bIsGLES2, g_bGodMode, g_bMaxSpeed, g_bHalfSpeed, g_bBoostUp;
extern bool g_bShadowPass, g_bReversed, g_bRender2d, g_bIsTouching, g_bWasTouching, g_bAbortFlag;
extern bool g_bEnterTransition, g_bInTransition;
extern int g_ShopArea, m_stickerBoostPropIndex;
extern u32 g_VoucherIdx, g_ticks;
extern float g_particleScrollX, g_whiteOut, g_musicVolume, g_timeSinceAdvert, g_resolutionScalar;
extern float g_resolutionScalarRecip, g_fovY, g_cameraWobble, g_frameDeltaTime, g_transitionTicks;
extern FVec3 g_focusPos, g_cameraPos, g_cameraUp, g_eyePos, g_eyeDir, g_lightcol, g_ambientcol;
extern Matrix44 g_view, g_proj, g_viewproj, g_lightViewProj, g_shadowViewProj;
extern FrustumClip g_frustumClip;
}
