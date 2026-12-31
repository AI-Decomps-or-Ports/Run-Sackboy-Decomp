#pragma once
/* What can be known of AppMain without the layout of the screens. The pages that a screen contains include this one, and
 * everything else includes AppMain.h. */
#include "Analytics.h"
#include "AudioFX.h"
#include "PlayerState.h"
#include "types.h"
#include "Vectormath.h"

class Font;
class FrontEnd;
class FreeTypeFont;
class Game;
class GenericModel;
class Player;
class Screen;
struct FrustumClip;
class ParamTable;
class PrimitiveBuffer;
class StickerBook;
class Tether;
class Texture;
class ToolTipManager;
namespace Menu { class NagPage; struct Poppit; }
namespace Particle { class Manager; }

struct AudioManager {
    static AudioManager g_audioManager;
    void Init();
    void Pause();
    void Resume();
    void SetMasterGain(float gain);
    void Stop();
    void Release();
};

namespace Resource {
void IapRequestProductData();
int GetDeviceVariant();
bool SupportOpenGLES3();
int GetDevice();
int GetScreenWidth();
int GetScreenHeight();
int GetLocale();
bool FacebookHasPublishPermissions();
void FacebookResetScore();
int IapFindProduct(const char* id);
bool IapRequestPurchase(int product);
bool IapPurchaseSucceeded();
bool IapPurchaseFailed();
bool IapPurchaseCancelled();
void IapResetPurchase();
const char* IapGetLastProduct();
bool IsInternetAvailable();
bool FacebookHasConnection();
void FacebookLogin(bool unknown);
void FacebookLogout();
int IapGetRestorePurchaseState();
void OpenURL(const char* url);
bool TouchGetActive(int touch);
bool TouchIsRear(int touch);
FVec2 TouchGetPosition(int touch);
bool IapAvailable();
bool IapProductDataAvailable();
void ShowSystemNoInternet();
void ShowSystemIapUnavailable();
void ShowSystemIapNoProductData();
void ShowSystemGenericIapError();
}
const char* GetLoc(int stringId, int locale);
int FindLocale(const char* code, bool unknown1, bool unknown2);


void AudioPauseMusic();
void AudioResumeMusic();
void AudioSetMusicVolume(float volume);

namespace AppMain {
enum FontStyle { FONT_STYLE_0, FONT_COUNT = 29 };

/** Numbers of the screens for SetUpdateHandler. */
enum UpdateHandlerId { HANDLER_FRONT_END = 0, HANDLER_GAME = 1, HANDLER_STICKER_BOOK = 2 };

extern Screen *g_pCurrentScreen, *g_pPendingScreen;
extern StickerBook* g_pStickerBook;
extern bool g_bScreenChangeRequested, g_bInitialised, g_bLoaded, g_bResourceReady, g_bHaveEntered, g_bBackPressed;
extern bool g_bAttemptPause;
extern int g_initStep, g_loadStep, g_advertPurchaseCheck;
extern float g_transitionPos;
extern Texture *g_pFeTex, *g_pStickerTex, *g_pCubeMapTex, *g_pLoadingTex;
extern float g_shadowHalfX, g_shadowHalfY, g_reflectAlpha;

extern const char *kProductBubblePack1String, *kProductBubblePack2String, *kProductBubblePack3String;
extern const char *kProductBubblePack4String, *kProductBubblePack5String, *kProductBubblePack6String;
extern const char *kProductBubblePackSaleString;
extern const char *kProductHeartPack1String, *kProductHeartPack2String, *kProductHeartPack3String;
extern const char *kProductHeartPack4String, *kProductHeartPack5String, *kProductHeartPack6String;
extern const char *kProductDoubleBubbleString, *kProductStickerChance, *kProductFreeBost, *kProductAutoShield;
extern const char *kProductBumperpack, *kProductMegaPack, *kProductCostumeSantaClaus;

extern Game* g_pGame;
extern FrontEnd* g_pFrontEnd;
extern PlayerState g_playerState;
extern Analytics g_analytics;
extern ToolTipManager g_ToolTipManager;
extern ParamTable g_paramTable;
extern Menu::Poppit* g_pPoppit;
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
extern float g_resolutionScalarRecip, g_fovY, g_cameraWobble, g_frameDeltaTime;
extern int g_transitionTicks;
extern FVec3 g_focusPos, g_cameraPos, g_cameraUp, g_eyePos, g_eyeDir, g_lightcol, g_ambientcol;
extern Vectormath::Aos::Matrix4 g_view;
extern Vectormath::Aos::Matrix4 g_viewproj, g_lightViewProj, g_shadowViewProj, g_proj;
extern FrustumClip g_frustumClip;
extern GenericModel* g_pLocator;

PlayerState* GetPlayerState();
Player* GetPlayer();
Game* GetGame();
Tether* GetTether();
Texture* GetTetherTex();
PrimitiveBuffer* GetPrimitiveBuffer();
FreeTypeFont* GetTrueTypeFont(FontStyle style);
int GetTrueTypeFontSize(FontStyle style);
bool Project(const FVec3& position, FVec2& outScreen);
bool Unproject(const FVec3& screenPosition, FVec3& outPoint);
const Matrix44& GetView();
const FVec3& GetEyePos();
Menu::Poppit* GetPoppit();
void SetAmbientColour(const FVec3& colour);
void SetDiffuseColour(const FVec3& colour);
ToolTipManager* GetToolTipManager();
float GetMusicVolume();
bool OwnsDoubleBubble();
bool OwnsFreeBoosts();
bool OwnsMoreGoodies();
bool OwnsAutoShield();
bool OwnsSantaCostume();
bool GetCreditsActive();
bool GetPaused();
void SetPaused(bool pause);
void SetRender2d(bool render2d);
bool IsEnteringTransition();
bool IsInTransition();
void StartTransition();
UpdateHandlerId GetUpdateHandler();
void SetWhiteOut(float amount);
void AddSnow(int count, float unknown1, float unknown2);
void ReleaseFeTex();
void ReleaseStickerTex();
bool CheckSeason();
float GetLogicalWidth();
float GetLogicalHeight();
FVec2 PhysicalToLogical(const FVec2& position);
FVec2 LogicalToPhysical(const FVec2& position);
}
