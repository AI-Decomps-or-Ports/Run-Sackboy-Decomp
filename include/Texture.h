#pragma once
#include "types.h"
#include <string.h>

/** A decoded picture: 32 bits per pixel. */
struct JPG {
    bool succeeded;      /* 0x0 */
    u32 width;           /* 0x4 */
    u32 height;          /* 0x8 */
    u32* pixels;         /* 0xc */

    JPG(unsigned char* data, u32 size, unsigned char* alphaData, u32 alphaSize);
    ~JPG();
};

struct PNG {
    bool succeeded;      /* 0x0, probably */
    u32 width;           /* 0x4 */
    u32 height;          /* 0x8 */
    u32* pixels;         /* 0xc */
};

/** One named picture inside a texture (an "atlas"). */
struct SubImage {
    u32 nameCrc;         /* 0x0 */
    int x, y;            /* 0x4 */
    int width, height;   /* 0xc */
    float u0, v0;        /* 0x14 */
    float u1, v1;        /* 0x1c */
    float recipTextureWidth, recipTextureHeight;  /* 0x24 */
};

/** A picture on the graphics card, or a frame buffer to draw into. */
class Texture {
public:
    volatile bool pending;   /* 0x0: the file is still being loaded. The code of the constructors shows the volatile. */
    int file;                /* 0x4, for AsyncFile */
    Texture* prevPending;    /* 0x8 */
    Texture* nextPending;    /* 0xc */
    u32 id;                  /* 0x10 */
    u32 depthId;             /* 0x14 */
    u32 framebuffer;         /* 0x18 */
    u16 width;               /* 0x1c */
    u16 height;              /* 0x1e */
    UNKNOWN(0x20, 0x24);
    bool unknown24;          /* 0x24 */
    bool isCubeMap;          /* 0x25 */
    bool ownsId;             /* 0x26 */
    bool ownsDepthId;        /* 0x27 */
    bool ownsFramebuffer;    /* 0x28 */
    bool depthOnly;          /* 0x29 */
    bool wrapU;              /* 0x2a */
    bool wrapV;              /* 0x2b */
    float unknown2c;         /* 0x2c */
    int subImageCount;       /* 0x30 */
    SubImage* subImages;     /* 0x34 */
    Texture* next;           /* 0x38 */
    Texture* prev;           /* 0x3c */
    bool isLost;             /* 0x40: the graphics context went away */
    char* fileCopy;          /* 0x44, kept to load the texture again */
    u32 fileCopySize;        /* 0x48 */

    static Texture* g_pFirstPending;
    static Texture* m_pFirst;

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
    Texture(const void* data, u32 size, bool cubeMap, const void* atlas, u32 atlasSize, const char* name,
            bool unused = false) {
        memset(this, 0, sizeof(*this));
        pending = false;
        wrapU = false;
        wrapV = false;
        Init(data, size, cubeMap, atlas, atlasSize, name, unused);
    }
    Texture(JPG* picture);
    Texture(PNG* picture);
    Texture(int width, int height, bool createFramebuffer, int existingId, int existingFramebuffer, int existingDepthId,
            bool unused);
    ~Texture();

    bool Init(const void* data, u32 size, bool cubeMap, const void* atlas, u32 atlasSize, const char* name, bool unused);
    bool Init(int width, int height, bool createFramebuffer, int existingId, int existingFramebuffer,
              int existingDepthId, bool unused);
    static void UpdateAsync();
    void SetWrapU(bool wrap);
    void SetWrapV(bool wrap);
    bool GetAtlasInfo(char* text, u32& position, u32 size, SubImage& outImage);
    bool SetData(void* pixels);
    void Enable(u32 unit) const;
    bool BeginFramebuffer(bool clear);
    bool EndFramebuffer();
    void Lost();
    void Restore();
    static void AllLost();
    static void RestoreAll();
    bool LoadPKM(const char* data);

    bool IsValid() const { return id != 0 || depthId != 0; }
    u32 GetWidth() const { return width; }
    u32 GetHeight() const { return height; }
    const SubImage* GetSubImage(u32 index) const { return index < subImageCount ? &subImages[index] : NULL; }

    /** Takes the texture off the list of those that wait for their file. */
    void RemoveFromPending() {
        if (g_pFirstPending == this)
            g_pFirstPending = nextPending;
        if (prevPending)
            prevPending->nextPending = nextPending;
        if (nextPending)
            nextPending->prevPending = prevPending;
        prevPending = NULL;
        nextPending = NULL;
    }

private:
    void AddToAll() {
        isLost = false;
        next = m_pFirst;
        prev = NULL;
        m_pFirst = this;
        if (next)
            next->prev = this;
    }
};
