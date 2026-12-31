#include "Texture.h"

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <stdio.h>
#include <stdlib.h>

#include "AsyncFile.h"
#include "Crc.h"

#define GL_TEXTURE_COMPARE_MODE 0x884c
#define GL_TEXTURE_COMPARE_FUNC 0x884d
#define GL_COMPARE_REF_TO_TEXTURE 0x884e

namespace Resource { bool SupportOpenGLES3(); }

Texture* Texture::g_pFirstPending;
Texture* Texture::m_pFirst;

/** Head of a texture file. */
struct TextureFileHeader {
    UNKNOWN(0x0, 0x4);
    u32 dataOffset;      /* 0x4 */
    u32 dataSize;        /* 0x8 */
    int format;          /* 0xc, a TextureFileFormat */
    u32 width;           /* 0x10 */
    u32 height;          /* 0x14 */
};

enum TextureFileFormat {
    TEXTURE_FORMAT_RGBA,
    TEXTURE_FORMAT_ATC,
    TEXTURE_FORMAT_ATC_ALPHA,
    TEXTURE_FORMAT_ETC1
};

/** Loads at most one texture whose file has arrived. */
void Texture::UpdateAsync() {
    Texture* following = g_pFirstPending;
    while (Texture* texture = following) {
        following = texture->nextPending;
        if (AsyncFile::IsReady(texture->file) == true) {
            void* data = AsyncFile::GetData(texture->file);
            u32 size = AsyncFile::GetSize(texture->file);
            texture->pending = false;
            texture->Init(data, size, false, NULL, 0, AsyncFile::GetPath(texture->file), false);
            texture->SetWrapU(texture->wrapU);
            texture->SetWrapV(texture->wrapV);
            AsyncFile::Release(texture->file);
            texture->pending = false;
            texture->RemoveFromPending();
            return;
        }
    }
}

/** Loads a texture file, or loads it again from the copy that is kept.
 *  ORIGINAL BEHAVIOR: a damaged line of the atlas is not counted, but still gets a place, so the last ones may be written
 *  behind the end of the array. */
bool Texture::Init(const void* data, u32 size, bool cubeMap, const void* atlas, u32 atlasSize, const char* name,
                   bool unused) {
    if (pending) {
        pending = false;
        RemoveFromPending();
    }
    glGetError();
    id = 0;
    depthId = 0;
    framebuffer = 0;
    bool restoring = fileCopy == data;
    isLost = false;
    if (!restoring) {
        ownsId = true;
        ownsDepthId = false;
        ownsFramebuffer = true;
        depthOnly = false;
        width = 0;
        height = 0;
        unknown24 = false;
        isCubeMap = cubeMap;
        unknown2c = -1.0f;
        subImageCount = 0;
        subImages = NULL;
        fileCopy = new char[size];
        fileCopySize = size;
        memcpy(fileCopy, data, size);
        AddToAll();
    }
    const TextureFileHeader* header = (const TextureFileHeader*)data;
    const char* pixels = (const char*)data + header->dataOffset;
    width = header->width;
    height = header->height;
    glGetError();
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    if (header->format == TEXTURE_FORMAT_ATC)
        glCompressedTexImage2D(GL_TEXTURE_2D, 0, GL_ATC_RGB_AMD, width, height, 0, header->dataSize, pixels);
    if (header->format == TEXTURE_FORMAT_ATC_ALPHA)
        glCompressedTexImage2D(GL_TEXTURE_2D, 0, GL_ATC_RGBA_EXPLICIT_ALPHA_AMD, width, height, 0, header->dataSize,
                               pixels);
    if (header->format == TEXTURE_FORMAT_ETC1)
        glCompressedTexImage2D(GL_TEXTURE_2D, 0, GL_ETC1_RGB8_OES, width, height, 0, header->dataSize, pixels);
    if (header->format == TEXTURE_FORMAT_RGBA) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        SetWrapU(false);
        SetWrapV(false);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    if (!restoring) {
        if (atlas) {
            u32 position = 0;
            SubImage image;
            while (position < atlasSize) {
                if (GetAtlasInfo((char*)atlas, position, atlasSize, image) == true)
                    subImageCount++;
            }
            if (subImageCount) {
                subImages = new SubImage[subImageCount];
                position = 0;
                int i = 0;
                while (position < atlasSize) {
                    GetAtlasInfo((char*)atlas, position, atlasSize, subImages[i]);
                    i++;
                }
            }
        }
    } else {
        SetWrapU(wrapU);
        SetWrapV(wrapV);
    }
    return id || depthId;
}

void Texture::SetWrapU(bool wrap) {
    wrapU = wrap;
    if (id) {
        if (isCubeMap) {
            glBindTexture(GL_TEXTURE_CUBE_MAP, id);
            if (wrap == true)
                glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_REPEAT);
            else
                glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        } else {
            glBindTexture(GL_TEXTURE_2D, id);
            if (wrap == true)
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            else
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        }
    }
}

void Texture::SetWrapV(bool wrap) {
    wrapV = wrap;
    if (id) {
        if (isCubeMap) {
            glBindTexture(GL_TEXTURE_CUBE_MAP, id);
            if (wrap == true)
                glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_REPEAT);
            else
                glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        } else {
            glBindTexture(GL_TEXTURE_2D, id);
            if (wrap == true)
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            else
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
    }
}

static inline bool SkipSpaces(char* text, u32& position, u32 size) {
    while (text[position] <= ' ' && position < size)
        position++;
    return position < size;
}

static inline bool SkipName(char* text, u32& position, u32 size, u32& outLength) {
    outLength = 0;
    while (position < size && text[position] != '=' && text[position] > '!') {
        position++;
        outLength++;
    }
    return position < size;
}

static inline bool SkipLine(char* text, u32& position, u32 size) {
    while (text[position] > '\r' && position < size)
        position++;
    return position < size;
}

/** Reads one line of an atlas description: "name = x y width height".
 *  ORIGINAL BEHAVIOR: a last line without a line end is not accepted. */
bool Texture::GetAtlasInfo(char* text, u32& position, u32 size, SubImage& outImage) {
    if (SkipSpaces(text, position, size) == true) {
        const char* name = text + position;
        u32 nameLength;
        if (SkipName(text, position, size, nameLength) == true) {
            if (SkipSpaces(text, position, size) == true) {
                outImage.nameCrc = Crc32((const u8*)name, nameLength);
                if (text[position++] == '=') {
                    if (position < size) {
                        if (SkipSpaces(text, position, size)) {
                            int x = 0, y = 0, imageWidth = 0, imageHeight = 0;
                            sscanf(text + position, "%d %d %d %d", &x, &y, &imageWidth, &imageHeight);
                            if (SkipLine(text, position, size) == true) {
                                outImage.recipTextureWidth = 1.0f / width;
                                outImage.recipTextureHeight = 1.0f / height;
                                outImage.x = x;
                                outImage.y = y;
                                outImage.width = imageWidth;
                                outImage.height = imageHeight;
                                outImage.u0 = x * outImage.recipTextureWidth;
                                outImage.v0 = y * outImage.recipTextureHeight;
                                outImage.u1 = (x + imageWidth) * outImage.recipTextureWidth;
                                outImage.v1 = (y + imageHeight) * outImage.recipTextureHeight;
                                return true;
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

Texture::Texture(JPG* picture) {
    memset(this, 0, sizeof(*this));
    Init(picture->width, picture->height, false, 0, 0, -1, false);
    SetWrapU(false);
    SetWrapV(false);
    SetData(picture->pixels);
}

/** Makes an empty texture, or one to draw into. For the three numbers: 0 makes a new object, -1 leaves it out. */
bool Texture::Init(int newWidth, int newHeight, bool createFramebuffer, int existingId, int existingFramebuffer,
                   int existingDepthId, bool unused) {
    bool restoring = ownsId | ownsDepthId;
    pending = false;
    wrapU = true;
    wrapV = true;
    subImages = NULL;
    width = newWidth;
    height = newHeight;
    isCubeMap = false;
    isLost = false;
    if (!restoring) {
        next = NULL;
        prev = NULL;
        fileCopy = NULL;
        fileCopySize = 0;
    }
    id = 0;
    depthId = 0;
    ownsId = false;
    ownsDepthId = false;
    ownsFramebuffer = false;
    depthOnly = false;
    framebuffer = existingFramebuffer;
    if (existingId) {
        id = existingId;
    } else {
        ownsId = true;
        glGenTextures(1, &id);
    }
    if (existingDepthId) {
        depthId = existingDepthId;
    } else {
        ownsDepthId = true;
        glGenTextures(1, &depthId);
    }
    if (existingId < 0)
        id = 0;
    if (existingDepthId < 0)
        depthId = 0;
    if (!id)
        depthOnly = true;
    if (ownsId && id) {
        u32* pixels = new u32[newHeight * newWidth];
        memset(pixels, 0, newHeight * newWidth * 4);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        SetWrapU(true);
        SetWrapV(true);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, newWidth, newHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glBindTexture(GL_TEXTURE_2D, 0);
        width = newWidth;
        height = newHeight;
        delete[] pixels;
    }
    if (ownsDepthId && depthId) {
        glBindTexture(GL_TEXTURE_2D, depthId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (Resource::SupportOpenGLES3() == true) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, newWidth, newHeight, 0, GL_DEPTH_COMPONENT,
                     GL_UNSIGNED_SHORT, NULL);
        glBindTexture(GL_TEXTURE_2D, 0);
        width = newWidth;
        height = newHeight;
    }
    if (createFramebuffer == true) {
        SetWrapU(false);
        SetWrapV(false);
        ownsFramebuffer = true;
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        if (id)
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, id, 0);
        else
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
        if (depthId) {
            if (ownsDepthId) {
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthId, 0);
            } else {
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthId);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthId);
            }
        } else {
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, 0, 0);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_TEXTURE_2D, 0, 0);
        }
        glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }
    if (!restoring)
        AddToAll();
    return true;
}

bool Texture::SetData(void* pixels) {
    glBindTexture(GL_TEXTURE_2D, id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    return glGetError() == GL_NO_ERROR;
}

Texture::Texture(PNG* picture) {
    memset(this, 0, sizeof(*this));
    Init(picture->width, picture->height, false, 0, 0, -1, false);
    SetWrapU(false);
    SetWrapV(false);
    SetData(picture->pixels);
}

Texture::Texture(int width, int height, bool createFramebuffer, int existingId, int existingFramebuffer,
                 int existingDepthId, bool unused) {
    memset(this, 0, sizeof(*this));
    Init(width, height, createFramebuffer, existingId, existingFramebuffer, existingDepthId, false);
}

Texture::~Texture() {
    if (pending) {
        AsyncFile::Cancel(file);
        pending = false;
        RemoveFromPending();
        return;
    }
    if (fileCopy)
        delete[] fileCopy;
    if (next)
        next->prev = prev;
    if (prev)
        prev->next = next;
    if (m_pFirst == this)
        m_pFirst = next;
    if (ownsId && id) {
        glDeleteTextures(1, &id);
        id = 0;
    }
    if (ownsDepthId && depthId) {
        glDeleteTextures(1, &depthId);
        depthId = 0;
    }
    if (ownsFramebuffer && framebuffer) {
        glDeleteFramebuffers(1, &framebuffer);
        framebuffer = 0;
    }
    if (subImages) {
        delete[] subImages;
        subImages = NULL;
    }
}

void Texture::Enable(u32 unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    if (isCubeMap) {
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, id);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
        if (depthOnly)
            glBindTexture(GL_TEXTURE_2D, depthId);
        else
            glBindTexture(GL_TEXTURE_2D, id);
    }
}

/** From now on, everything is drawn into this texture. */
bool Texture::BeginFramebuffer(bool clear) {
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glViewport(0, 0, width, height);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    if (depthId) {
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    } else {
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
    }
    if (clear == true) {
        u32 mask = 0;
        if (id)
            mask |= GL_COLOR_BUFFER_BIT;
        if (depthId)
            mask |= GL_DEPTH_BUFFER_BIT;
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(mask);
    }
    return glGetError() == GL_NO_ERROR;
}

bool Texture::EndFramebuffer() { return true; }

void Texture::Lost() {
    if (!isLost) {
        if (ownsId && id) {
            glDeleteTextures(1, &id);
            id = 0;
        }
        if (ownsDepthId && depthId) {
            glDeleteTextures(1, &depthId);
            depthId = 0;
        }
        if (ownsFramebuffer && framebuffer) {
            glDeleteFramebuffers(1, &framebuffer);
            framebuffer = 0;
        }
        isLost = true;
    }
}

void Texture::Restore() {
    if (fileCopy)
        Init(fileCopy, fileCopySize, false, NULL, 0, NULL, false);
    else
        Init(width, height, ownsFramebuffer, ownsId ? 0 : -1, ownsFramebuffer ? 0 : -1, ownsDepthId ? 0 : -1, false);
}

void Texture::AllLost() {
    for (Texture* texture = m_pFirst; texture; texture = texture->next)
        texture->Lost();
}

void Texture::RestoreAll() {
    for (Texture* texture = m_pFirst; texture; texture = texture->next)
        texture->Restore();
}

/** ORIGINAL BEHAVIOR: reads the sizes in the wrong byte order (they are big-endian in a PKM file). */
bool Texture::LoadPKM(const char* data) {
    if (*(const u16*)(data + 6) == 0) {
        u32 fileWidth = *(const u16*)(data + 12);
        u32 fileHeight = *(const u16*)(data + 14);
        glCompressedTexImage2D(GL_TEXTURE_2D, 0, GL_ETC1_RGB8_OES, fileWidth, fileHeight, 0,
                               ((fileHeight + 3) >> 2) * ((fileWidth + 3) >> 2) * 8, data + 16);
        return true;
    }
    return false;
}
