#include "PrimitiveBuffer.h"

#include <GLES2/gl2.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "BufferObject.h"
#include "Font.h"
#include "FreeTypeFont.h"
#include "GenericMesh.h"
#include "Shaders.h"
#include "Texture.h"

#define PI 3.14159f
#define DEGREES_TO_RADIANS (PI / 180.0f)

namespace Resource { int GetScreenWidth(); }

static float g_glintX;

static u32 MakeBinding(Program* program) {
    u32 binding = program->GetAttributeIndex("position") & 15;
    binding |= (program->GetAttributeIndex("texcoord") & 15) << 4;
    binding |= (program->GetAttributeIndex("color") & 15) << 8;
    return binding;
}

PrimitiveBuffer::PrimitiveBuffer(u32 bytes, u32 buffersToMake) {
    size = bytes;
    maxVertices = bytes / sizeof(Vertex) + 1;
    bufferCount = buffersToMake;
    currentBuffer = 0;
    clipMin.x = 0.0f;
    clipMin.y = 0.0f;
    clipMax.x = 1.0f;
    clipMax.y = 1.0f;
    scale.x = 1.0f;
    scale.y = 1.0f;
    uvScale.x = 1.0f;
    uvScale.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    uvOffset.x = 0.0f;
    uvOffset.y = 0.0f;
    vertices = new Vertex[maxVertices];
    Shaders::ProgramInfo* tex2D = Shaders::GetProgram(Shaders::PRIM_BUFFER_TEX_2D);
    Shaders::ProgramInfo* texGlint2D = Shaders::GetProgram(Shaders::PRIM_BUFFER_TEX_GLINT_2D);
    Shaders::ProgramInfo* col2D = Shaders::GetProgram(Shaders::PRIM_BUFFER_COL_2D);
    Shaders::ProgramInfo* tex3D = Shaders::GetProgram(Shaders::PRIM_BUFFER_TEX_3D);
    Shaders::ProgramInfo* col3D = Shaders::GetProgram(Shaders::PRIM_BUFFER_COL_3D);
    bindingTex2D = MakeBinding(tex2D->program);
    bindingTexGlint2D = MakeBinding(texGlint2D->program);
    bindingCol2D = MakeBinding(col2D->program);
    bindingTex3D = MakeBinding(tex3D->program);
    bindingCol3D = MakeBinding(col3D->program);
    for (u32 i = 0; i < bufferCount; i++) {
        buffers[i] = new VertexBuffer(bytes, true, NULL);
        buffers[i]->attributeCount = 3;
        buffers[i]->stride = sizeof(Vertex);
        buffers[i]->format = VERTEX_FLOAT2 | VERTEX_FLOAT2 << 4 | VERTEX_UBYTE4N << 8;
    }
    isRotated = false;
    vertexCount = 1;
    command = 0;
    blendMode = BLEND_KEEP;
    primType = PRIM_TRIANGLES;
    texture = NULL;
    InitCommand();
    Resource::GetScreenWidth();
}

PrimitiveBuffer::~PrimitiveBuffer() {
    delete[] vertices;
    for (u32 i = 0; i < bufferCount; i++) {
        delete buffers[i];
        buffers[i] = NULL;
    }
}

/** From now on, positions go from 0 to width and 0 to height. */
void PrimitiveBuffer::SetCoordinateSpace(float width, float height, bool flip, bool rotate) {
    if (rotate == true) {
        scale.x = 2.0f / height;
        scale.y = -2.0f / width;
        offset.x = -1.0f;
        offset.y = 1.0f;
        if (flip == true) {
            scale.x = -scale.x;
            offset.x = 1.0f;
        }
    } else {
        scale.x = 2.0f / width;
        scale.y = 2.0f / height;
        offset.x = -1.0f;
        offset.y = -1.0f;
        if (flip == true) {
            scale.y = -scale.y;
            offset.y = 1.0f;
        }
    }
    isRotated = rotate;
}

void PrimitiveBuffer::SetCoordinateSpaceUV(float scaleX, float scaleY, float offsetX, float offsetY) {
    uvScale = FVec2(scaleX, scaleY);
    uvOffset = FVec2(offsetX, offsetY);
}

void PrimitiveBuffer::SetTexture(const Texture* newTexture) {
    Command* current = GetCommand();
    if (current->texture != newTexture) {
        current = CheckNewCommand();
        current->texture = newTexture;
        texture = newTexture;
    }
}

/** Starts a new command if the current one already has something to draw. */
PrimitiveBuffer::Command* PrimitiveBuffer::CheckNewCommand() {
    Command* current = GetCommand();
    if (current->vertexCount) {
        command = vertexCount++;
        InitCommand();
        current = GetCommand();
    }
    return current;
}

void PrimitiveBuffer::SetBlendMode(BlendMode mode) {
    Command* current = GetCommand();
    if (current->blendMode != mode) {
        current = CheckNewCommand();
        current->blendMode = mode;
        blendMode = mode;
    }
}

void PrimitiveBuffer::SetPrimType(PrimType type) {
    Command* current = GetCommand();
    if (current->primType != type) {
        current = CheckNewCommand();
        current->primType = type;
        primType = type;
    }
}

void PrimitiveBuffer::InitCommand() {
    Command* current = GetCommand();
    current->firstVertex = vertexCount;
    current->vertexCount = 0;
    current->blendMode = blendMode;
    current->primType = primType;
    current->texture = texture;
}

/** Draws everything collected so far, and starts again. */
bool PrimitiveBuffer::Render(bool is3D, bool upload) {
    g_glintX += 0.01f;
    if (g_glintX > 4.0f)
        g_glintX = -4.0f;
    if (upload) {
        void* data = buffers[currentBuffer]->Lock();
        memcpy(data, vertices, vertexCount * sizeof(Vertex));
        buffers[currentBuffer]->Unlock();
        Shaders::ProgramInfo* tex = Shaders::GetProgram(Shaders::PRIM_BUFFER_TEX_2D);
        Shaders::ProgramInfo* glint = Shaders::GetProgram(Shaders::PRIM_BUFFER_TEX_GLINT_2D);
        Shaders::ProgramInfo* col = Shaders::GetProgram(Shaders::PRIM_BUFFER_COL_2D);
        u32 bindingGlint = bindingTexGlint2D;
        u32 bindingCol, bindingTex;
        if (is3D == true) {
            tex = Shaders::GetProgram(Shaders::PRIM_BUFFER_TEX_3D);
            col = Shaders::GetProgram(Shaders::PRIM_BUFFER_COL_3D);
            bindingCol = bindingCol3D;
            bindingTex = bindingTex3D;
        } else {
            bindingCol = bindingCol2D;
            bindingTex = bindingTex2D;
        }
        Program* texProgram = tex->program;
        Program* glintProgram = glint->program;
        Program* colProgram = col->program;
        ParamTable* parameters = tex->paramTable;
        parameters->Set(ParamTable::kGlintX, &g_glintX);
        u8 lastBlendMode = 255;
        for (u32 i = 0; i < vertexCount;) {
            Command* current = (Command*)&vertices[i];
            if (current->vertexCount == 0)
                break;
            if (current->blendMode != lastBlendMode && current->blendMode != BLEND_KEEP) {
                if (current->blendMode == BLEND_NONE) {
                    glDisable(GL_BLEND);
                } else {
                    glEnable(GL_BLEND);
                    glEnable(GL_BLEND);
                    switch (current->blendMode) {
                    case BLEND_ALPHA:
                    case BLEND_GLINT:
                        glBlendEquation(GL_FUNC_ADD);
                        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                        break;
                    case BLEND_DEST_ALPHA:
                        glBlendEquation(GL_FUNC_ADD);
                        glBlendFunc(GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA);
                        break;
                    case BLEND_ADD:
                        glBlendEquation(GL_FUNC_ADD);
                        glBlendFunc(GL_ONE, GL_ONE);
                        break;
                    case BLEND_ALPHA_ADD:
                        glBlendEquation(GL_FUNC_ADD);
                        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                        break;
                    }
                }
                lastBlendMode = current->blendMode;
            }
            parameters->Set(ParamTable::kScale, &scale);
            parameters->Set(ParamTable::kScaleUV, &uvScale);
            parameters->Set(ParamTable::kTranslate, &offset);
            parameters->Set(ParamTable::kTranslateUV, &uvOffset);
            if (current->texture) {
                parameters->Set(ParamTable::kTex, current->texture);
                if (lastBlendMode == BLEND_GLINT) {
                    glintProgram->Enable();
                    Shaders::SetProgramConstants(glint);
                    buffers[currentBuffer]->Enable(0, bindingGlint, 0);
                } else {
                    texProgram->Enable();
                    Shaders::SetProgramConstants(tex);
                    buffers[currentBuffer]->Enable(0, bindingTex, 0);
                }
            } else {
                colProgram->Enable();
                Shaders::SetProgramConstants(col);
                buffers[currentBuffer]->Enable(0, bindingCol, 0);
            }
            if (current->primType == PRIM_TRIANGLES)
                glDrawArrays(GL_TRIANGLES, current->firstVertex, current->vertexCount);
            else
                glDrawArrays(GL_LINES, current->firstVertex, current->vertexCount);
            GenericMesh::m_metricsIndexCount += current->vertexCount;
            GenericMesh::m_metricsMeshCount++;
            i += current->vertexCount + 1;
        }
        currentBuffer = (currentBuffer + 1) % bufferCount;
    }
    vertexCount = 1;
    command = 0;
    blendMode = BLEND_KEEP;
    primType = PRIM_TRIANGLES;
    texture = NULL;
    InitCommand();
    return true;
}

#define FORMAT_TEXT()                                                                                                  \
    char text[512];                                                                                                    \
    va_list arguments;                                                                                                 \
    va_start(arguments, format);                                                                                       \
    vsprintf(text, format, arguments);                                                                                 \
    va_end(arguments)

void PrimitiveBuffer::Print(Font* font, const FVec2& position, float size, u32 colour, const char* format, ...) {
    if (font && font->texture) {
        FORMAT_TEXT();
        SetPrimType(PRIM_TRIANGLES);
        u32 length = strlen(text);
        BlendMode oldBlendMode = (BlendMode)GetCommand()->blendMode;
        SetBlendMode(BLEND_ALPHA);
        SetTexture(font->texture);
        FVec2 cursor = position;
        float lineHeight = font->lineHeight * size;
        for (u32 i = 0; i < length; i++) {
            u8 c = text[i];
            const Glyph& glyph = font->glyphs[c];
            FVec2 p0(cursor.x + glyph.offset.x * size, cursor.y + glyph.offset.y * size);
            FVec2 p1(p0.x + glyph.size.x * size, p0.y);
            FVec2 p2(p1.x, p0.y + glyph.size.y * size);
            FVec2 p3(p0.x, p2.y);
            AddQuad(p0, p1, p2, p3, glyph.uv0, FVec2(glyph.uv1.x, glyph.uv0.y), glyph.uv1,
                    FVec2(glyph.uv0.x, glyph.uv1.y), colour, colour, colour, colour);
            if (c == '\n') {
                cursor.x = position.x;
                cursor.y += lineHeight;
            } else {
                cursor.x += glyph.advance * size;
            }
        }
        SetBlendMode(oldBlendMode);
    }
}

void PrimitiveBuffer::PrintClip(Font* font, const FVec2& position, float size, u32 colour, const char* format, ...) {
    if (font && font->texture) {
        FORMAT_TEXT();
        SetPrimType(PRIM_TRIANGLES);
        u32 length = strlen(text);
        BlendMode oldBlendMode = (BlendMode)GetCommand()->blendMode;
        SetBlendMode(BLEND_ALPHA);
        SetTexture(font->texture);
        FVec2 cursor = position;
        float lineHeight = font->lineHeight * size;
        for (u32 i = 0; i < length; i++) {
            u8 c = text[i];
            const Glyph& glyph = font->glyphs[c];
            FVec2 p0(cursor.x + glyph.offset.x * size, cursor.y + glyph.offset.y * size);
            FVec2 p1(p0.x + glyph.size.x * size, p0.y + glyph.size.y * size);
            AddQuadClipFast(p0, p1, glyph.uv0, glyph.uv1, colour, colour, colour, colour);
            if (c == '\n') {
                cursor.x = position.x;
                cursor.y += lineHeight;
            } else {
                cursor.x += glyph.advance * size;
            }
        }
        SetBlendMode(oldBlendMode);
    }
}

void PrimitiveBuffer::PrintExtent(FVec2* outSize, Font* font, float size, const char* text) {
    if (!text || !font || !font->texture) {
        *outSize = FVec2(0.0f, 0.0f);
        return;
    }
    u32 length = strlen(text);
    float lineHeight = font->lineHeight;
    float x = 0.0f, y = 0.0f;
    float height = 0.0f, width = 0.0f;
    for (u32 i = 0; i < length; i++) {
        u8 c = text[i];
        if (c == '\n') {
            x = 0.0f;
            y += lineHeight;
        } else {
            x += font->glyphs[c].advance;
        }
        if (width < x)
            width = x;
        float bottom = y + font->glyphs[c].size.y;
        if (height < bottom)
            height = bottom;
    }
    outSize->y = height * size;
    outSize->x = width * size;
}

void PrimitiveBuffer::PrintExtent(FVec2* outSize, FreeTypeFont* font, int size, const char* text) {
    if (!text || !font) {
        *outSize = FVec2(0.0f, 0.0f);
        return;
    }
    FreeTypeFont::Metrics metrics;
    font->GetMetrics(text, size, metrics, FreeTypeFont::JUSTIFY_LEFT, 0xffffffff);
    outSize->x = metrics.width;
    outSize->y = metrics.height + metrics.offsetY;
}

/** Moves a text so that it lies as asked around its position. */
static inline void Align(float& x, float& y, float width, float height, u32 align) {
    if (align & TEXT_ALIGN_RIGHT)
        x -= width;
    if (align & TEXT_ALIGN_BOTTOM)
        y -= height;
    if (align & TEXT_ALIGN_CENTRE)
        x -= width * 0.5f;
    if (align & TEXT_ALIGN_MIDDLE)
        y -= height * 0.5f;
}

/** ORIGINAL BEHAVIOR (here and below): the height is that of the texture, the width only that of the text. */
void PrimitiveBuffer::Print(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour, u32 align,
                            const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, (FreeTypeFont::Justify)(align & 3));
        if (textTexture) {
            float width = textTexture->GetWidth() * scale;
            float height = textTexture->GetHeight() * scale;
            float x = position.x;
            float y = position.y;
            Align(x, y, metrics.width * scale, height, align);
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            AddQuad(FVec2(x, y), FVec2(x + width, y), FVec2(x + width, y + height),
                    FVec2(x, y + height), FVec2(0.0f, 1.0f), FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f),
                    FVec2(0.0f, 0.0f), colour, colour, colour, colour);
        }
    }
}

void PrimitiveBuffer::Print(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour,
                            const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, FreeTypeFont::JUSTIFY_LEFT);
        float x = position.x;
            float width = textTexture->GetWidth() * scale;
        float height = textTexture->GetHeight() * scale;
        float y = position.y + metrics.offsetY;
        SetBlendMode(BLEND_ALPHA);
        SetTexture(textTexture);
        AddQuad(FVec2(x, y), FVec2(x + width, y), FVec2(x + width, y + height),
                FVec2(x, y + height), FVec2(0.0f, 1.0f), FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f),
                FVec2(0.0f, 0.0f), colour, colour, colour, colour);
    }
}

void PrimitiveBuffer::PrintClip(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour,
                                u32 align, const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, (FreeTypeFont::Justify)(align & 3));
        if (textTexture) {
            float width = textTexture->GetWidth() * scale;
            float height = textTexture->GetHeight() * scale;
            float x = position.x;
            float y = position.y;
            Align(x, y, metrics.width * scale, height, align);
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            AddQuadClipFast(FVec2(x, y), FVec2(x + width, y + height), FVec2(0.0f, 1.0f), FVec2(1.0f, 0.0f),
                            colour, colour, colour, colour);
        }
    }
}

void PrimitiveBuffer::PrintClip(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour,
                                const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, FreeTypeFont::JUSTIFY_LEFT);
        if (textTexture) {
            float x = position.x;
            float width = textTexture->GetWidth() * scale;
            float height = textTexture->GetHeight() * scale;
            float y = position.y + metrics.offsetY;
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            AddQuadClipFast(FVec2(x, y), FVec2(x + width, y + height), FVec2(0.0f, 1.0f), FVec2(1.0f, 0.0f),
                            colour, colour, colour, colour);
        }
    }
}

static inline FVec2 Rotate(const FVec2& v, float radians) {
    float s = sinf(radians);
    float c = cosf(radians);
    return FVec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

static inline FVec2 operator+(const FVec2& a, const FVec2& b) { return FVec2(a.x + b.x, a.y + b.y); }
static inline FVec2 operator-(const FVec2& a, const FVec2& b) { return FVec2(a.x - b.x, a.y - b.y); }

void PrimitiveBuffer::PrintRotate(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees,
                                  u32 colour, u32 align, const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, (FreeTypeFont::Justify)(align & 3));
        if (textTexture) {
            float width = textTexture->GetWidth() * scale;
            float height = textTexture->GetHeight() * scale;
            FVec2 origin = position;
            float x = origin.x;
            float y = origin.y;
            Align(x, y, metrics.width * scale, height, align);
            float radians = degrees * DEGREES_TO_RADIANS;
            FVec2 toStart = Rotate(FVec2(x - origin.x, y - origin.y), radians);
            FVec2 right = Rotate(FVec2(width, 0.0f), radians);
            FVec2 down = Rotate(FVec2(0.0f, height), radians);
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            FVec2 corner = origin + toStart;
            AddQuad(corner, corner + right, corner + (right + down), corner + down, FVec2(0.0f, 1.0f),
                    FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f), FVec2(0.0f, 0.0f), colour, colour, colour, colour);
        }
    }
}

void PrimitiveBuffer::PrintRotateClip(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees,
                                      u32 colour, u32 align, const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, (FreeTypeFont::Justify)(align & 3));
        if (textTexture) {
            float width = textTexture->GetWidth() * scale;
            float height = textTexture->GetHeight() * scale;
            FVec2 origin = position;
            float x = origin.x;
            float y = origin.y;
            Align(x, y, metrics.width * scale, height, align);
            float radians = degrees * DEGREES_TO_RADIANS;
            FVec2 toStart = Rotate(FVec2(x - origin.x, y - origin.y), radians);
            FVec2 right = Rotate(FVec2(width, 0.0f), radians);
            FVec2 down = Rotate(FVec2(0.0f, height), radians);
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            FVec2 corner = origin + toStart;
            AddQuadClip(corner, corner + right, corner + (right + down), corner + down, FVec2(0.0f, 1.0f),
                        FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f), FVec2(0.0f, 0.0f), colour);
        }
    }
}

void PrimitiveBuffer::PrintRotate(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees,
                                  u32 colour, const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, FreeTypeFont::JUSTIFY_LEFT);
        if (textTexture) {
            float width = textTexture->GetWidth() * scale;
            float height = textTexture->GetHeight() * scale;
            FVec2 origin = position;
            origin.y += metrics.offsetY;
            float x = origin.x;
            float y = origin.y;
            float radians = degrees * DEGREES_TO_RADIANS;
            FVec2 toStart = Rotate(FVec2(x - origin.x, y - origin.y), radians);
            FVec2 right = Rotate(FVec2(width, 0.0f), radians);
            FVec2 down = Rotate(FVec2(0.0f, height), radians);
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            FVec2 corner = origin + toStart;
            AddQuad(corner, corner + right, corner + (right + down), corner + down, FVec2(0.0f, 1.0f),
                    FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f), FVec2(0.0f, 0.0f), colour, colour, colour, colour);
        }
    }
}

void PrimitiveBuffer::PrintRotateClip(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees,
                                      u32 colour, const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, FreeTypeFont::JUSTIFY_LEFT);
        if (textTexture) {
            float width = textTexture->GetWidth() * scale;
            float height = textTexture->GetHeight() * scale;
            FVec2 origin = position;
            origin.y += metrics.offsetY;
            float x = origin.x;
            float y = origin.y;
            float radians = degrees * DEGREES_TO_RADIANS;
            FVec2 toStart = Rotate(FVec2(x - origin.x, y - origin.y), radians);
            FVec2 right = Rotate(FVec2(width, 0.0f), radians);
            FVec2 down = Rotate(FVec2(0.0f, height), radians);
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            FVec2 corner = origin + toStart;
            AddQuadClip(corner, corner + right, corner + (right + down), corner + down, FVec2(0.0f, 1.0f),
                        FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f), FVec2(0.0f, 0.0f), colour);
        }
    }
}

/** A text along a circle. inside: the letters stand on the inside of the circle, and it runs the other way round.
 *  ORIGINAL BEHAVIOR: the outer radius is multiplied by the scale although the text height already is. */
void PrimitiveBuffer::PrintCircle(FreeTypeFont* font, const FVec2& centre, int size, float scale, float startDegrees,
                                  float radius, bool inside, u32 colour, const char* format, ...) {
    if (font) {
        FORMAT_TEXT();
        FreeTypeFont::Metrics metrics;
        Texture* textTexture = font->RenderWithCache(text, size, metrics, FreeTypeFont::JUSTIFY_LEFT);
        if (textTexture) {
            float width = textTexture->GetWidth();
            float height = textTexture->GetHeight();
            SetBlendMode(BLEND_ALPHA);
            SetTexture(textTexture);
            float textWidth = width * scale;
            float innerRadius = scale * radius;
            float outerRadius = (height * scale + radius) * scale;
            int segments = (int)(textWidth * 0.125f);
            float circumference = (innerRadius + outerRadius) * PI;
            if (inside == true)
                circumference = -circumference;
            float s0 = sinf(startDegrees * DEGREES_TO_RADIANS);
            float c0 = cosf(startDegrees * DEGREES_TO_RADIANS);
            float stepU = 1.0f / segments;
            float stepDegrees = textWidth / circumference * -360.0f / segments;
            float angle = startDegrees;
            float u0 = 0.0f;
            for (int i = 0; i < segments; i++) {
                angle += stepDegrees;
                float s1 = sinf(angle * DEGREES_TO_RADIANS);
                float c1 = cosf(angle * DEGREES_TO_RADIANS);
                float u1 = u0 + stepU;
                FVec2 outer0(outerRadius * s0 + centre.x, outerRadius * c0 + centre.y);
                FVec2 outer1(outerRadius * s1 + centre.x, outerRadius * c1 + centre.y);
                FVec2 inner1(innerRadius * s1 + centre.x, innerRadius * c1 + centre.y);
                FVec2 inner0(innerRadius * s0 + centre.x, innerRadius * c0 + centre.y);
                if (inside == true)
                    AddQuad(outer0, outer1, inner1, inner0, FVec2(u0, 0.0f), FVec2(u1, 0.0f), FVec2(u1, 1.0f),
                            FVec2(u0, 1.0f), colour, colour, colour, colour);
                else
                    AddQuad(outer0, outer1, inner1, inner0, FVec2(u0, 1.0f), FVec2(u1, 1.0f), FVec2(u1, 0.0f),
                            FVec2(u0, 0.0f), colour, colour, colour, colour);
                s0 = s1;
                c0 = c1;
                u0 = u1;
            }
        }
    }
}

void PrimitiveBuffer::Print(Font* font, const FVec2& position, float size, u32 colour, u32 align, const char* format,
                            ...) {
    if (font && font->texture) {
        FORMAT_TEXT();
        SetPrimType(PRIM_TRIANGLES);
        u32 length = strlen(text);
        BlendMode oldBlendMode = (BlendMode)GetCommand()->blendMode;
        SetBlendMode(BLEND_ALPHA);
        SetTexture(font->texture);
        FVec2 extent;
        PrintExtent(&extent, font, size, text);
        u32 horizontal = align & 3;
        u32 vertical = align & 12;
        float startX = 0.0f;
        if (horizontal == TEXT_ALIGN_CENTRE)
            startX = extent.x * -0.5f;
        else if (horizontal == TEXT_ALIGN_RIGHT)
            startX = -extent.x;
        float startY = 0.0f;
        if (vertical == TEXT_ALIGN_MIDDLE)
            startY = extent.y * -0.5f;
        else if (vertical == TEXT_ALIGN_BOTTOM)
            startY = -extent.y;
        startX = floorf(startX);
        startY = floorf(startY);
        FVec2 cursor(startX + position.x, startY + position.y);
        float lineHeight = font->lineHeight * size;
        for (u32 i = 0; i < length; i++) {
            u8 c = text[i];
            const Glyph& glyph = font->glyphs[c];
            FVec2 p0(cursor.x + glyph.offset.x * size, cursor.y + glyph.offset.y * size);
            FVec2 p1(p0.x + glyph.size.x * size, p0.y);
            FVec2 p2(p1.x, p0.y + glyph.size.y * size);
            FVec2 p3(p0.x, p2.y);
            AddQuad(p0, p1, p2, p3, glyph.uv0, FVec2(glyph.uv1.x, glyph.uv0.y), glyph.uv1,
                    FVec2(glyph.uv0.x, glyph.uv1.y), colour, colour, colour, colour);
            if (c == '\n') {
                cursor.x = startX + position.x;
                cursor.y += lineHeight;
            } else {
                cursor.x += glyph.advance * size;
            }
        }
        SetBlendMode(oldBlendMode);
    }
}

void PrimitiveBuffer::PrintClip(Font* font, const FVec2& position, float size, u32 colour, u32 align,
                                const char* format, ...) {
    if (font && font->texture) {
        FORMAT_TEXT();
        SetPrimType(PRIM_TRIANGLES);
        u32 length = strlen(text);
        BlendMode oldBlendMode = (BlendMode)GetCommand()->blendMode;
        SetBlendMode(BLEND_ALPHA);
        SetTexture(font->texture);
        FVec2 extent;
        PrintExtent(&extent, font, size, text);
        u32 horizontal = align & 3;
        u32 vertical = align & 12;
        float startX = 0.0f;
        if (horizontal == TEXT_ALIGN_CENTRE)
            startX = extent.x * -0.5f;
        else if (horizontal == TEXT_ALIGN_RIGHT)
            startX = -extent.x;
        float startY = 0.0f;
        if (vertical == TEXT_ALIGN_MIDDLE)
            startY = extent.y * -0.5f;
        else if (vertical == TEXT_ALIGN_BOTTOM)
            startY = -extent.y;
        startX = floorf(startX);
        startY = floorf(startY);
        FVec2 cursor(startX + position.x, startY + position.y);
        float lineHeight = font->lineHeight * size;
        for (u32 i = 0; i < length; i++) {
            u8 c = text[i];
            const Glyph& glyph = font->glyphs[c];
            FVec2 p0(cursor.x + glyph.offset.x * size, cursor.y + glyph.offset.y * size);
            FVec2 p1(p0.x + glyph.size.x * size, p0.y + glyph.size.y * size);
            AddQuadClipFast(p0, p1, glyph.uv0, glyph.uv1, colour, colour, colour, colour);
            if (c == '\n') {
                cursor.x = startX + position.x;
                cursor.y += lineHeight;
            } else {
                cursor.x += glyph.advance * size;
            }
        }
        SetBlendMode(oldBlendMode);
    }
}
