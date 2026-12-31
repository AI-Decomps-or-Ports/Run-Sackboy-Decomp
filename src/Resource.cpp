#include "Resource.h"

#include <GLES2/gl2.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "Android.h"
#include "AsyncFile.h"
#include "Audio.h"
#include "Pak.h"

// Parts of other modules that are used here. Their own headers describe them in full.
int FindLocale(const char* name, bool, bool);
void CacheLocalesFormatDecMark();
namespace AsyncFile { int Request(const char* path, Priority priority); }

class Texture {
public:
    volatile bool pending;   /* 0x0: the file is still being loaded. The code of the constructor shows the volatile. */
    int file;                /* 0x4, for AsyncFile */
    Texture* prevPending;    /* 0x8 */
    Texture* nextPending;    /* 0xc */
    u32 id;                  /* 0x10 */
    u32 depthId;             /* 0x14 */
    UNKNOWN(0x18, 0x2a);
    bool wrapU;              /* 0x2a */
    bool wrapV;              /* 0x2b */
    UNKNOWN(0x2c, 0x4c);

    static Texture* g_pFirstPending;

    /** The file that is loaded in the background will become the texture. */
    Texture(int pendingFile) {
        memset(this, 0, sizeof(*this));
        pending = true;
        file = pendingFile;
        wrapU = false;
        wrapV = false;
        nextPending = g_pFirstPending;
        g_pFirstPending = this;
        if (nextPending)
            nextPending->prevPending = this;
    }
    Texture(const void* data, u32 size, bool cubeMap, const void* atlas, u32 atlasSize, const char* name, bool unused) {
        memset(this, 0, sizeof(*this));
        pending = false;
        wrapU = false;
        wrapV = false;
        Init(data, size, cubeMap, atlas, atlasSize, name, unused);
    }
    Texture(int width, int height, bool createFramebuffer, int existingId, int existingFramebuffer, int existingDepthId,
            bool unused);
    ~Texture();
    bool Init(const void* data, u32 size, bool cubeMap, const void* atlas, u32 atlasSize, const char* name, bool unused);
    bool SetData(void* pixels);
    void SetWrapU(bool wrap);
    void SetWrapV(bool wrap);
    bool IsValid() const { return id != 0 || depthId != 0; }
};

class Font {
public:
    bool loaded;             /* 0x0 */
    UNKNOWN(0x1, 0x2414);

    Font(const void* data, u32 size, Texture* texture);
    ~Font();
};

class Program {
public:
    u32 id;                  /* 0x0 */
    UNKNOWN(0x4, 0x2c);

    Program() : id(0) {}
    ~Program();
    int Init(const char* vertexSource, const char* fragmentSource, bool es3);
};

struct VoucherServiceURL {
    /** What the address of the voucher server is made of. */
    struct VoucherServiceURLParams {
        const char* region;
        const char* text2;
        const char* text1;
    };
    static bool GetURLFromRegion(VoucherServiceURLParams& params, char* outUrl);
};

namespace Resource {
extern Pak::Archive* g_pArchive[2];
extern Pak::File* g_pArchiveFile[2];

/** Copies a text with its closing zero. */
static inline void CopyText(char* out, const char* text) { memcpy(out, text, strlen(text) + 1); }

void SetSaveDir(const char* path) {
    memset(g_saveDataPath, 0, sizeof(g_saveDataPath));
    strcpy(g_saveDataPath, path);
}

void SetSaveID(const char* id) {
    memset(g_saveDataID, 0, sizeof(g_saveDataID));
    strcpy(g_saveDataID, id);
}

void SetUniqueDeviceID(const char* id) {
    memset(g_deviceID, 0, sizeof(g_deviceID));
    strcpy(g_deviceID, id);
}

/** Chooses the font for the language of the player. */
void UpdateFontRegion() {
    g_fontRegion = 0;
    if (g_currentLocale == FindLocale("zh-hans", true, false))
        g_fontRegion = 1;
    if (g_currentLocale == FindLocale("zh-hant", true, false))
        g_fontRegion = 2;
    if (g_currentLocale == FindLocale("ru", true, false))
        g_fontRegion = 5;
    if (g_currentLocale == FindLocale("ko", true, false))
        g_fontRegion = 4;
    if (g_currentLocale == FindLocale("jp", true, false))
        g_fontRegion = 3;
    if (g_currentLocale == FindLocale("ar", true, false))
        g_fontRegion = 6;
}

int GetFontRegion() { return g_fontRegion; }
void InitGameRegion() { g_gameRegion = 0; }
int GetGameRegion() { return g_gameRegion; }

/** Takes the language from the settings of the phone. */
void UpdateLocale() {
    AConfiguration* configuration = AConfiguration_new();
    AConfiguration_fromAssetManager(configuration, GetAssetManager());
    char name[32] = "en-GB";
    AConfiguration_getLanguage(configuration, name);
    AConfiguration_getCountry(configuration, name + 3);
    if (name[3] == 0)
        name[2] = 0;
    g_currentLocale = FindLocale(name, true, true);
    AConfiguration_delete(configuration);
    UpdateFontRegion();
    CacheLocalesFormatDecMark();
}

int GetLocale() { return g_currentLocale; }

/** Finds out which kind of compressed texture the graphics chip has.
 *  ORIGINAL BEHAVIOR: only shadows depend on it. The files are always for Adreno chips, see GetTextureExt. */
void DetectGpuCapabilities() {
    const char* extensions = (const char*)glGetString(GL_EXTENSIONS);
    if (strstr(extensions, "GL_EXT_shadow_samplers"))
        g_bSupportShadows = true;
    if (strstr(extensions, "GL_EXT_texture_compression_dxt1"))
        g_deviceVariant = 2;
    if (strstr(extensions, "GL_AMD_compressed_ATC_texture"))
        g_deviceVariant = 3;
    if (strstr(extensions, "GL_IMG_texture_compression_pvrtc") && g_bSupportShadows)
        g_deviceVariant = 1;
}

/** File extension of models and textures in the data files. */
const char* GetModelExt() { return "adrenomodel"; }
const char* GetTextureExt() { return "atc"; }

int GetDeviceVariant() { return g_deviceVariant; }

/** Always 6 in the Android build. */
int GetDevice() { return 6; }

/** Always 3 in the Android build. */
int GetOrient() { return 3; }

int GetScreenWidth() { return g_width; }
int GetScreenHeight() { return g_height; }
bool SupportPostEffects() { return true; }
bool SupportOpenGLES3() { return g_bHaveOpenGLES3; }

void SetSystemFramebuffer() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, g_width, g_height);
}

void SetPrimaryFramebuffer() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, g_width, g_height);
}

u32 GetDepthTextureIndex() { return 0; }
bool BeginRender2D() { return true; }

void SetSearchPath(const char* path) {
    if (!path)
        path = "";
    memcpy(g_searchPath, path, strlen(path) + 1);
}

Pak::Archive** GetArchive(int& outCount) {
    outCount = g_archiveCount;
    return g_pArchive;
}

float OneFrameInSeconds() { return 1.0f / 60.0f; }
int OneSecondInTicks() { return 60; }

/** Nanoseconds, from a clock that only runs forward. */
u64 GetTime() {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long long)now.tv_sec * 1000000000 + now.tv_nsec;
}

float GetTimeInSeconds(u64 time) { return (float)((double)time / 1000000000.0); }

void Close() { ClosePak(); }

bool TouchIsRear(int touch) { return false; }
bool TouchGetActive(int touch) { return g_touchID[touch] != 0; }
bool TouchGetTap(int touch) { return g_bTouchTap[touch]; }
bool TouchGetDrag(int touch) { return g_bTouchDrag[touch]; }
bool TouchGetHold(int touch) { return g_bTouchHold[touch]; }
FVec2 TouchGetStartPosition(int touch) { return g_touchStartPosition[touch]; }
FVec2 TouchGetPosition(int touch) { return g_touchPosition[touch]; }
FVec2 TouchGetEndPosition(int touch) { return g_touchEndPosition[touch]; }
FVec2 TouchGetDragDelta(int touch) { return g_touchDragDelta[touch]; }
int GetMaxTouch() { return 5; }
FVec3 AccelerometerGetPosition() { return g_accelerometerPosition; }

void ResetTouchDragDelta(u32 touch) {
    g_touchDragDelta[touch].x = 0.0f;
    g_touchDragDelta[touch].y = 0.0f;
}

void OnUpdateAccelerometer(float x, float y, float z) {
    g_accelerometerPosition.x = x;
    g_accelerometerPosition.y = y;
    g_accelerometerPosition.z = z;
}

bool DocumentFileExists(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file)
        return false;
    fclose(file);
    return true;
}

/** The archive with this file; the patch is looked at before the main one. Null if there is none. */
Pak::Archive* FindArchiveForFile(const char* path) {
    for (int i = g_archiveCount - 1; i >= 0; i--)
        if (g_pArchive[i]->Find(path) != -1)
            return g_pArchive[i];
    return 0;
}

/** The path with the search path in front, if there is such a file. */
const char* ResolveFile(const char* path) {
    static char resolved[512];
    sprintf(resolved, "%s%s", g_searchPath, path);
    if (FindArchiveForFile(resolved))
        return resolved;
    return path;
}

const char* GetResourcePath(const char* name, const char* extension) {
    static char path[1024];
    sprintf(path, "%s.%s", name, extension);
    return path;
}

/** Opens the two archives; the names come without ".obb". False if they are open already or the main one is damaged. */
bool OpenPak(const char* mainName, const char* patchName) {
    if (g_pArchive[0])
        return false;
    for (int i = 0; i < 2; i++) {
        g_pArchive[i] = 0;
        g_pArchiveFile[i] = 0;
    }

    g_pArchiveFile[0] = new Pak::File(GetResourcePath(mainName, "obb"), true);
    g_pArchive[0] = new Pak::Archive(g_pArchiveFile[0], 0xbaff1ed, 773);
    CopyText(g_pArchive[0]->path, GetResourcePath(mainName, "obb"));
    if (!g_pArchive[0]->count)
        return false;
    g_archiveCount++;

    g_pArchiveFile[1] = new Pak::File(GetResourcePath(patchName, "obb"), true);
    if (g_pArchiveFile[1]->IsValid()) {
        g_pArchive[1] = new Pak::Archive(g_pArchiveFile[1], 0xbaff1ed, 773);
        CopyText(g_pArchive[1]->path, GetResourcePath(patchName, "obb"));
        if (g_pArchive[1]->count)
            g_archiveCount++;
    } else {
        delete g_pArchiveFile[1];
        g_pArchiveFile[1] = 0;
    }
    return true;
}

bool ClosePak() {
    if (!g_pArchive[0] || !g_pArchiveFile[0])
        return false;
    for (u32 i = 0; i < g_archiveCount; i++) {
        g_pArchiveFile[i]->Close();
        delete g_pArchiveFile[i];
        delete g_pArchive[i];
        g_pArchive[i] = 0;
        g_pArchiveFile[i] = 0;
    }
    return true;
}

/** Opens the data files of the game: 25 and 42 are the version codes that they came with. */
bool Init() {
    char mainName[256], patchName[256];
    sprintf(mainName, "%s/Android/obb/com.playstation.runsackboyrun/main.25.com.playstation.runsackboyrun",
            engine_getExternalStorageDirectory());
    sprintf(patchName, "%s/Android/obb/com.playstation.runsackboyrun/patch.42.com.playstation.runsackboyrun",
            engine_getExternalStorageDirectory());
    if (OpenPak(mainName, patchName) == true) {
        g_pCompanionAppCertData = LoadFile("ec/googleadwordsp", "ios", g_uCompanionAppCertDataSize);
        return g_pCompanionAppCertData != 0;
    }
    return false;
}

/** ORIGINAL BEHAVIOR: a file that is in no archive is loaded through a null pointer; the messages go nowhere. */
char* LoadFile(const char* name, const char* extension, u32& outSize) {
    char path[256];
    if (extension)
        sprintf(path, "%s.%s", name, extension);
    else
        CopyText(path, name);
    const char* resolved = ResolveFile(path);
    Pak::Archive* archive = FindArchiveForFile(resolved);
    if (!archive)
        sprintf(path, "Failed to load %s.%s from pak file", name, extension);
    char* data = archive->Load(resolved, &outSize);
    if (!data)
        sprintf(path, "Failed to load %s.%s from pak file", name, extension);
    return data;
}

/** Seconds since the last call. */
float GetTimeElapsed() {
    timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    double now = time.tv_sec + time.tv_nsec / 1000000000.0;
    float elapsed = now - g_lastTime;
    g_lastTime = now;
    return elapsed;
}

struct HashPlayerID {
    u32 words[4];
};

/** Always zero in the Android build. */
HashPlayerID GetHashPlayerID() {
    /** The first half is never used. Its meaning is unknown. */
    static struct Id {
        u32 unknown0[4];
        HashPlayerID hash;
        Id() { memset(&hash, 0, sizeof(hash)); }
    } id;
    return id.hash;
}

Pak::File* OpenFile(const char* path) {
    path = ResolveFile(path);
    Pak::Archive* archive = FindArchiveForFile(path);
    if (!archive)
        return 0;
    Pak::File* file = new Pak::File(archive, path, false, false);
    if (!file->IsValid()) {
        delete file;
        return 0;
    }
    return file;
}

/** Starts loading a file in the background. */
int RequestFile(const char* name, const char* extension, AsyncFile::Priority priority) {
    char path[512];
    if (extension)
        sprintf(path, "%s.%s", name, extension);
    else
        CopyText(path, name);
    return AsyncFile::Request(ResolveFile(path), priority);
}

bool FileExists(const char* name, const char* extension) {
    char path[256];
    if (extension)
        sprintf(path, "%s.%s", name, extension);
    else
        CopyText(path, name);
    return FindArchiveForFile(ResolveFile(path)) != 0;
}

/** ORIGINAL BEHAVIOR: like the other LoadFile. */
char* LoadFile(const char* name, const char* extension) {
    char path[256];
    if (extension)
        sprintf(path, "%s.%s", name, extension);
    else
        CopyText(path, name);
    const char* resolved = ResolveFile(path);
    Pak::Archive* archive = FindArchiveForFile(resolved);
    if (!archive)
        sprintf(path, "Failed to load %s.%s from pak file", name, extension);
    char* data = archive->Load(resolved, 0);
    if (!data)
        sprintf(path, "Failed to load %s.%s from pak file", name, extension);
    return data;
}

Program* LoadProgram(const char* vertexName, const char* fragmentName, bool es3) {
    char* vertexSource = LoadFile(vertexName, "vsh");
    char* fragmentSource = LoadFile(fragmentName, "fsh");
    Program* program = new Program();
    if (program->Init(vertexSource, fragmentSource, es3)) {
        delete[] vertexSource;
        delete[] fragmentSource;
        return program;
    }
    delete program;
    delete[] vertexSource;
    delete[] fragmentSource;
    return 0;
}

Texture* InitTexture(const void* data, u32 size, const char* name, bool cubeMap, const void* atlas, u32 atlasSize,
                     bool unused) {
    return new Texture(data, size, cubeMap, atlas, atlasSize, name, unused);
}

Texture* LoadTexture(const char* name, bool inBackground, bool unused) {
    if (inBackground == true)
        return new Texture(RequestFile(name, GetTextureExt(), AsyncFile::PRIORITY_1));
    u32 size = 0;
    char* data = LoadFile(name, GetTextureExt(), size);
    Texture* texture = InitTexture(data, size, name, false, 0, 0, unused);
    delete[] data;
    return texture;
}

/** A texture with a table of the pictures in it. ORIGINAL BEHAVIOR: the table is never freed. */
Texture* LoadAtlas(const char* name) {
    u32 atlasSize = 0;
    u32 size = 0;
    char* atlas = LoadFile(name, "atlas", atlasSize);
    char* data = LoadFile(name, GetTextureExt(), size);
    Texture* texture = InitTexture(data, size, name, false, atlas, atlasSize, false);
    delete[] data;
    return texture;
}

Texture* LoadCubeMap(const char* name) {
    u32 size = 0;
    char* data = LoadFile(name, GetTextureExt(), size);
    Texture* texture = InitTexture(data, size, name, true, 0, 0, false);
    delete[] data;
    return texture;
}

AudioEffect* LoadAudioEffect(const char* name) {
    u32 size = 0;
    char path[256];
    sprintf(path, "Audio/%s", name);
    char* data = LoadFile(path, "wav", size);
    AudioEffect* effect = AudioManager::g_audioManager.CreateEffect(data, size);
    delete[] data;
    return effect;
}

/** ORIGINAL BEHAVIOR: the file of the texture is never freed, and if the metrics are bad, theirs is freed twice. */
Font* LoadFont(const char* name) {
    u32 textureSize = 0;
    char path[256];
    sprintf(path, "%s_0", name);
    char* data = LoadFile(path, GetTextureExt(), textureSize);
    Texture* texture = new Texture(data, textureSize, false, 0, 0, name, false);
    if (texture->IsValid()) {
        u32 size = 0;
        data = LoadFile(name, "fnt", size);
        Font* font = new Font(data, size, texture);
        delete[] data;
        if (font->loaded)
            return font;
        sprintf(path, "Failed to load font metrics: %s", name);
        delete font;
    }
    sprintf(path, "Failed to load font texture: %s", name);
    delete texture;
    delete[] data;
    return 0;
}

/** After half a second without moving, a touch counts as holding. */
void TouchUpdate() {
    for (int i = 0; i < 5; i++) {
        if (g_touchID[i]) {
            g_touchFramesSinceBegan[i]++;
            if (g_touchFramesSinceBegan[i] > 30 && !g_bTouchMoved[i])
                g_bTouchHold[i] = true;
        }
    }
}

static int FindTouch(u32 touch) {
    for (u32 i = 0; i < 5; i++)
        if (g_touchID[i] == touch)
            return i;
    return -1;
}

/** ORIGINAL BEHAVIOR: the flags of the last touch in the same place are not cleared here. */
void OnTouchBegan(u32 touch, float x, float y, bool rear) {
    int slot = FindTouch(0);
    if (slot == -1)
        return;
    g_touchID[slot] = touch;
    g_touchFramesSinceBegan[slot] = 0;
    g_touchPosition[slot].x = x;
    g_touchPosition[slot].y = y;
    g_touchStartPosition[slot].x = x;
    g_touchStartPosition[slot].y = y;
    g_touchDragDelta[slot].x = 0.0f;
    g_touchDragDelta[slot].y = 0.0f;
}

void OnTouchMoved(u32 touch, float x, float y) {
    int slot = FindTouch(touch);
    if (slot == -1)
        return;
    if (!g_bTouchHold[slot]) {
        g_bTouchDrag[slot] = true;
        g_bTouchMoved[slot] = true;
        g_touchDragDelta[slot].x = x - g_touchPosition[slot].x;
        g_touchDragDelta[slot].y = y - g_touchPosition[slot].y;
        g_touchPosition[slot].x = x;
        g_touchPosition[slot].y = y;
    }
}

void ResetTouches() {
    for (int i = 0; i < 5; i++) {
        g_touchID[i] = 0;
        g_bTouchDrag[i] = false;
        g_bTouchTap[i] = false;
        g_touchEndPosition[i].x = 0.0f;
        g_touchEndPosition[i].y = 0.0f;
    }
}

/** A short touch that didn't move is a tap. */
void OnTouchEnded(u32 touch, float x, float y) {
    int slot = FindTouch(touch);
    if (slot == -1)
        return;
    g_touchID[slot] = 0;
    g_touchEndPosition[slot].x = x;
    g_touchEndPosition[slot].y = y;
    g_bTouchDrag[slot] = false;
    if (g_touchFramesSinceBegan[slot] < 10 && !g_bTouchMoved[slot])
        g_bTouchTap[slot] = true;
}

/** Reads a file from the folder for saved games. Null if there is none. */
char* DocumentFileLoad(const char* name, u32* outSize) {
    char path[512];
    sprintf(path, "/%s/%s", g_saveDataPath, name);
    FILE* file = fopen(path, "rb");
    if (!file)
        return 0;
    fseek(file, 0, SEEK_END);
    u32 size = ftell(file);
    if (outSize)
        *outSize = size;
    fseek(file, 0, SEEK_SET);
    char* data = new char[size];
    fread(data, 1, size, file);
    fclose(file);
    return data;
}

bool DocumentFileSave(const char* name, void* data, u32 size) {
    char path[512];
    sprintf(path, "/%s/%s", g_saveDataPath, name);
    FILE* file = fopen(path, "wb");
    if (!file)
        return false;
    fwrite(data, 1, size, file);
    fclose(file);
    return true;
}

/** ORIGINAL BEHAVIOR: takes a whole path, unlike the two functions above. */
bool DocumentFileDelete(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file)
        return false;
    fclose(file);
    return remove(path) == 0;
}

int StringHeight(int fontSize);

/** Splits a text into lines and measures them. False if it doesn't fit: 10 lines of 254 characters. */
bool FormatString(const char* font, const char* text, int fontSize) {
    g_formatLineCount = 0;
    g_formatBoundWidth = 0;
    float size = fontSize;
    bool fits = true;
    int position = 0;
    while (g_formatLineCount < 10) {
        int length = 0;
        while (text[position + length] && text[position + length] != '\n' && length < 255) {
            g_tempLineInfo[g_formatLineCount].text[length] = text[position + length];
            length++;
        }
        position += length;
        g_tempLineInfo[g_formatLineCount].text[length] = 0;
        fits &= length != 255;
        int width = engine_RenderTextWidth(g_tempLineInfo[g_formatLineCount].text, font, size);
        g_tempLineInfo[g_formatLineCount].width = width;
        if (width > g_formatBoundWidth)
            g_formatBoundWidth = width;
        g_formatLineCount++;
        if (text[position] == '\n') {
            if (g_formatLineCount < 10) {
                position++;
            } else {
                fits = false;
                break;
            }
        } else if (!text[position]) {
            break;
        }
    }
    g_formatLineHeight = StringHeight(size);
    g_formatBoundHeight = g_formatLineCount * g_formatLineHeight;
    return fits;
}

/** Draws a text into a new texture. */
Texture* RasteriseString(const char* font, const char* text, int fontSize, int align) {
    FormatString(font, text, fontSize);
    int width = g_formatBoundWidth;
    int height = g_formatBoundHeight;
    float size = fontSize;
    Texture* texture = new Texture(width, height, false, 0, 0, -1, false);
    texture->SetWrapU(false);
    texture->SetWrapV(false);
    int y = 0;
    for (int i = 0; i < g_formatLineCount; i++) {
        int x = 0;
        if (align == 2)
            x = width - g_tempLineInfo[i].width;
        else if (align == 1)
            x = (width >> 1) - (g_tempLineInfo[i].width >> 1);
        engine_RenderText(g_tempLineInfo[i].text, font, size, texture->id, x, y);
        y += g_formatLineHeight;
    }
    return texture;
}

void GetStringMetrics(const char* font, const char* text, int fontSize, int align, int& outWidth, int& outHeight) {
    FormatString(font, text, fontSize);
    outWidth = g_formatBoundWidth;
    outHeight = g_formatBoundHeight;
}

/** Asks the PlayStation server for a voucher for one of the other LittleBigPlanet games. */
bool NetRequestVoucherBegin(const char* text1, const char* text2) {
    char url[256];
    VoucherServiceURL::VoucherServiceURLParams params;
    params.region = droid_GetRegion();
    params.text2 = text2;
    params.text1 = text1;
    if (VoucherServiceURL::GetURLFromRegion(params, url) == true)
        droid_VoucherRedeem(url, g_pCompanionAppCertData, g_uCompanionAppCertDataSize);
    return true;
}

// The constants of the string ids are not named yet.
bool FacebookShare(int type, const char* text1, const char* text2, const char* text3) {
    const char* text4 = GetLoc(0xc9, g_currentLocale);
    const char* text5 = GetLoc(0xca, g_currentLocale);
    facebook_Share(type, text1, text2, text3, text4, text5);
    return true;
}

void FacebookBrag(char* text) {
    const char* text2 = GetLoc(0xcc, g_currentLocale);
    const char* text3 = GetLoc(0xcd, g_currentLocale);
    char* message = new char[100];
    sprintf(message, GetLoc(0xcb, g_currentLocale), text);
    facebook_Brag(message, text2, text3);
    delete[] message;
}

/** Forgets the pictures of the friends. */
void InvalidateFacebookTexures() {
    for (int i = 0; i < 50; i++) {
        delete m_pLeaderboardFBIcons[i].texture;
        m_pLeaderboardFBIcons[i].texture = 0;
        m_pLeaderboardFBIcons[i].pixelsReady = false;
        m_pLeaderboardFBIcons[i].loaded = false;
    }
    facebook_SetProfilePictureDataNotReady();
}

void FacebookLogout() {
    InvalidateFacebookTexures();
    facebook_Logout();
}

/** Asks Java whether the picture of a friend is there, unless it has been loaded already. */
void GetFBDataReady(int index) {
    if (facebook_GetLeaderboardID(index) != m_pLeaderboardFBIcons[index].friendId ||
        !m_pLeaderboardFBIcons[index].loaded) {
        m_pLeaderboardFBIcons[index].friendId = facebook_GetLeaderboardID(index);
        m_pLeaderboardFBIcons[index].loaded = false;
        m_pLeaderboardFBIcons[index].pixelsReady = facebook_GetProfilePictureDataReady(index);
    }
}

/** The picture of a friend; null while it isn't there. */
Texture* FacebookGetAvatar(int index) {
    GetFBDataReady(index);
    for (int i = 0; i < 50; i++) {
        if (m_pLeaderboardFBIcons[index].friendId != 0 &&
            facebook_GetLeaderboardID(i) == m_pLeaderboardFBIcons[index].friendId) {
            if (!m_pLeaderboardFBIcons[index].texture)
                m_pLeaderboardFBIcons[index].texture = new Texture(64, 64, false, 0, 0, -1, false);
            if (m_pLeaderboardFBIcons[index].pixelsReady) {
                m_pLeaderboardFBIcons[index].texture->SetData(facebook_GetFacebookProfilePixels(i));
                m_pLeaderboardFBIcons[index].pixelsReady = false;
                m_pLeaderboardFBIcons[index].loaded = true;
                return m_pLeaderboardFBIcons[index].texture;
            }
            if (m_pLeaderboardFBIcons[index].loaded)
                return m_pLeaderboardFBIcons[index].texture;
        }
    }
    return 0;
}

enum NotificationMessageType { NOTIFICATION_MESSAGE_0 };

void SetupLocalNotification(NotificationMessageType type, int argument2, int value1, bool argument4, const char* format,
                            int value2) {
    SetupLocalAndroidNotification(type, argument2, value1, argument4, format, value2, GetLoc(0x9e, g_currentLocale));
}

// Features of other platforms. They do nothing in the Android build.
void PerformInitialLogins() {}
void OpenAppStoreReview() {}
void PostAchievement(u32 achievement, float percent, const char* name) {}
void PlayVideo() {}
bool IsVideoFinished() { return true; }

void OpenURL(const char* url) { droid_OpenURL(url); }
float ScreenGetDisplayDensity() { return GetDisplayDensity(); }
int StringHeight(int fontSize) { return fontSize + 4; }
void InitRender3d() { g_render3d = true; }

// Online play. The Android build has none: these are all empty.
bool NetActivityValid() { return true; }
int NetGetActivity() { return 0; }
bool NetStartFindActivity() { return false; }
bool NetIsInviteActive() { return false; }
void NetSetInviteActive(bool active) {}
void NetHandleInvite() {}
bool NetLeaderboardIsOpen() { return false; }
void NetLeaderboardBeginDisplay() {}
void NetLeaderboardSubmitWorldRank(u64 rank) {}
void NetLeaderboardSubmitOnlineRank(u64 rank) {}
void NetLeaderboardSubmitLapTime(int, int, int) {}
bool NetIsAuthenticated() { return true; }
bool NetSessionActive() { return false; }
bool NetConnectedAsHost() { return false; }
bool NetIsConnected() { return false; }
bool NetCreateSession(bool, bool) { return false; }
bool NetOpenLobby() { return false; }
bool NetCloseLobby() { return false; }
int NetGetHostCount() { return 0; }
bool NetJoinGame(int host) { return false; }
bool NetEndSession() { return false; }
bool NetSendData(void* data, u32 size) { return false; }
void NetSetReceiveCallback(void (*callback)(u8* data, u32 size)) {}
const char* NetGetHostName(int host) { return 0; }
bool NetUpdatePeerList() { return false; }
int NetGetCurrentPlayerCount() { return 0; }
int NetGetPeerCount() { return 0; }
const char* NetGetPeerName(int peer) { return 0; }
const char* NetGetMyPeerName() { return 0; }

// The store.
bool IapAvailable() { return iap_PurchaseAvailable(); }
void IapRequestProductData() { iap_RequestProductData(); }
bool IapProductDataAvailable() { return iap_ProductDataAvailable(); }
int IapGetProductCount() { return iap_GetProductCount(); }

int IapFindProduct(const char* id) {
    g_szLastProduct = id;
    return iap_FindProduct(id);
}

const char* IapGetProductPriceString(int product) { return iap_GetProductPriceString(product); }

/** ORIGINAL BEHAVIOR: nothing can be bought until InitRender3d has run. */
bool IapRequestPurchase(int product) {
    if (g_render3d)
        return iap_RequestPurchase(product);
    return false;
}

bool IapPurchaseSucceeded() { return iap_PurchaseSucceeded(); }
bool IapPurchaseFailed() { return iap_PurchaseFailed(); }
bool IapPurchaseCancelled() { return iap_PurchaseCancelled(); }
void IapResetPurchase() { iap_ResetPurchase(); }
void IapRestoreCompletedTransactions() {}
int IapGetRestorePurchaseState() { return 0; }
const char* IapGetLastProduct() { return g_szLastProduct; }

const char* GetUniqueUserID() { return "ANDROIDUSER"; }
const char* GetUniqueDeviceID() { return g_deviceID; }

// PlayStation voucher codes for the other LittleBigPlanet games.
const char* PSNGetRegion() { return droid_GetRegion(); }
bool NetRequestVoucherFailed() { return droid_NetRequestVoucherFailed(); }
bool NetRequestVoucherSucceeded() { return droid_NetRequestVoucherSucceeded(); }
const char* NetRequestGetVoucherData(u32& outSize) { return droid_NetRequestGetVoucherData(outSize); }
void NetRequestVoucherEnd() { droid_NetRequestVoucherReset(); }

// Downloads of the remote configuration and the advert pictures.
bool NetFileDownloadBegin(const char* url) { return droid_NetFileDownloadBegin(url); }
bool NetFileDownloadFailed() { return droid_NetFileDownloadFailed(); }
bool NetFileDownloadSucceeded() { return droid_NetFileDownloadSucceeded(); }
bool NetFileDownloadPending() { return false; }
void* NetFileDownloadGetData(u32& outSize) { return droid_NetFileDownloadGetData(outSize); }
void NetFileDownloadEnd() { droid_NetFileDownloadEnd(); }

// Typing text. Not available in the Android build.
void TextInputStringDialog(const char* title, const char* message, const char* text) {}
bool TextInputStringDialogActive() { return false; }
void SetTextInputStringDialogActive(bool active) {}
bool TextBeginInput() { return true; }
bool TextEndInput() { return true; }
const char* TextGetInputString() { return ""; }
void SetTextInputString(const char* text) {}

// Facebook.
void FacebookResetScore() { facebook_ResetScore(); }
bool FacebookHasConnection() { return facebook_HasConnection(); }
bool FacebookHasPublishPermissions() { return facebook_HasPublishPermissions(); }
void FacebookRequestPublishPermissions() { facebook_RequestPublishPermissions(); }
void FacebookSetBragSuccess(bool success) { facebook_SetBragSuccess(success); }
bool FacebookGetBragSuccess() { return facebook_GetBragSuccess(); }
void FacebookPostGraphObjectValue(int object, const char* value) {}
void FacebookSendScore(u32 score) { facebook_SendScore(score); }
void FacebookLogin(bool showDialog) { facebook_Login(showDialog); }
bool FacebookRequestingPermissions() { return facebook_RequestingPermissions(); }
bool FacebookLoggingIn() { return facebook_LoggingIn(); }
void FacebookUpdateLeaderboard() { facebook_UpdateLeaderboard(); }
int FacebookGotLeaderboard() { return facebook_GotLeaderboard(); }
int FacebookGetNumLeaderBoardResults() { return facebook_GetNumLeaderBoardResults(); }
void FacebookGetLeaderboardName(char* outName, int index) { facebook_GetLeaderboardName(outName, index); }
u32 FacebookGetLeaderboardID(int index) { return facebook_GetLeaderboardID(index); }
u32 FacebookGetLeaderboardScore(int index) { return facebook_GetLeaderboardScore(index); }
int FacebookGetMyLeaderboardPosition() { return facebook_GetMyLeaderboardPosition(); }
void* FacebookGetProfilePicturePixels(int index) { return facebook_GetFacebookProfilePixels(index); }
bool FacebookGetDataReady(int index) { return facebook_GetProfilePictureDataReady(index); }
bool FacebookGetCostumeBragStatus(int costume) { return facebook_GetBragStatus(costume); }
bool HasAvatar(int index) { return m_pLeaderboardFBIcons[index].texture != 0; }

void CheckNetworkTime() { CheckServerTime(); }
u32 GetNetworkTime() { return GetServerTime(); }
const char* GetLocalNotification() { return 0; }

// Google Analytics.
void AnalyticsInitialiseTracker(const char* id) {}
void AnalyticsEnable(bool enable) { analytics_Enable(enable); }

void AnalyticsSendSocial(const char* screen, const char* network, const char* action, const char* target) {
    analytics_SendSocial(screen, network, action, target);
}

void AnalyticsSendEvent(const char* screen, const char* category, const char* action, const char* label, int value) {
    analytics_SendEvent(screen, category, action, label, value);
}

void AnalyticsSendCustomMetric(const char* screen, AnalyticsMetrics metric, const char* value) {
    analytics_SendCustomMetric(screen, metric, value);
}

void AnalyticsSendCustomDimension(const char* screen, AnalyticsDimensions dimension, const char* value) {
    analytics_SendCustomDimension(screen, dimension, value);
}

// Video adverts.
bool AdvertIsReady(int zone) { return advert_IsReady(zone); }
void AdvertShowAdvert(int zone) { advert_ShowAdvert(zone); }
bool AdvertGetReward(int zone) { return advert_GetReward(zone); }

// System messages. The numbers are string ids; their constants are not named yet.
void ShowSystemSimpleDlg(const char* title, const char* message, const char* button) { ShowSystemMsgAndroid(message); }
void ShowSystemNoInternet() { ShowSystemMsgAndroid(GetLoc(0xd6, g_currentLocale)); }
void ShowSystemIapUnavailable() { ShowSystemMsgAndroid(GetLoc(0xd8, g_currentLocale)); }
void ShowSystemIapNoProductData() { ShowSystemMsgAndroid(GetLoc(0x226, g_currentLocale)); }
void ShowSystemGenericIapError() { ShowSystemMsgAndroid(GetLoc(0xda, g_currentLocale)); }
bool IsShowingSystemError() { return false; }

void PSNSignin() { CompanionUtilSignin(); }
u32 PSNGetLoginState() { return droid_PSNGetLoginState(); }
void PSNSetLoginState(u32 state) { droid_PSNSetLoginState(state); }
bool IsInternetAvailable() { return IsInternetAvailableAndroid(); }

}  // namespace Resource
