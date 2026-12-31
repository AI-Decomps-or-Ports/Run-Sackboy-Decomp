#pragma once
#include "VertexFormat.h"
#include "types.h"

class Font;
class FreeTypeFont;
class Texture;
class VertexBuffer;

#ifndef EMIT
#define EMIT __attribute__((used))  /* see Pak.h */
#endif

/** How a text lies around its position; one of the first two and one of the last two can be combined. */
enum TextAlign {
    TEXT_ALIGN_CENTRE = 1,
    TEXT_ALIGN_RIGHT = 2,
    TEXT_ALIGN_MIDDLE = 4,
    TEXT_ALIGN_BOTTOM = 8
};

/** Finds the point between two corners that lies on an edge of the clip rectangle, and what the texture shows there. */
inline void CutEdge(float limit, bool vertical, const FVec2& from, const FVec2& to, const FVec2& uvFrom,
                    const FVec2& uvTo, FVec2& outPosition, FVec2& outUv) {
    FVec2 step = to - from;
    FVec2 uvStep = uvTo - uvFrom;
    float part;
    if (vertical == true)
        part = (limit - from.y) / step.y;
    else
        part = (limit - from.x) / step.x;
    part = Abs(part);
    outPosition = from + step * part;
    outUv = uvFrom + uvStep * part;
}

/** Collects 2D triangles and draws them all at once. Commands sit between the vertices, in the same array: each one says
 *  how to draw the vertices behind it. */
class PrimitiveBuffer {
public:
    enum BlendMode {
        BLEND_NONE,
        BLEND_KEEP,              /* leaves the state as it is */
        BLEND_ALPHA,
        BLEND_DEST_ALPHA,
        BLEND_ADD,
        BLEND_ALPHA_ADD,
        BLEND_GLINT              /* like BLEND_ALPHA, with the moving shine */
    };
    enum PrimType { PRIM_TRIANGLES, PRIM_LINES };

    struct Vertex {
        FVec2 position;          /* 0x0 */
        FVec2 uv;                /* 0x8 */
        UBNVec4 colour;          /* 0x10 */

        VERTEX_FORMAT_BEGIN
        VERTEX_FIELD(FVec2, position)
        VERTEX_FIELD(FVec2, texcoord)
        VERTEX_FIELD(UBNVec4, color)
        VERTEX_FORMAT_END

        void Set(float x, float y, float u, float v, u32 newColour) {
            position.x = x;
            position.y = y;
            uv.x = u;
            uv.y = v;
            colour.Set(newColour);
        }
    };

    struct Command {
        const Texture* texture;  /* 0x0 */
        u16 firstVertex;         /* 0x4 */
        u16 vertexCount;         /* 0x6 */
        u8 blendMode;            /* 0x8 */
        u8 primType;             /* 0x9 */
    };

    u32 size;                    /* 0x0: bytes in each vertex buffer */
    u32 maxVertices;             /* 0x4 */
    u32 vertexCount;             /* 0x8, including the commands */
    u32 command;                 /* 0xc: position of the current command */
    u32 bufferCount;             /* 0x10 */
    bool isRotated;              /* 0x14 */
    u32 bindingTex2D;            /* 0x18 */
    u32 bindingTexGlint2D;       /* 0x1c */
    u32 bindingCol2D;            /* 0x20 */
    u32 bindingTex3D;            /* 0x24 */
    u32 bindingCol3D;            /* 0x28 */
    u8 blendMode;                /* 0x2c */
    u8 primType;                 /* 0x2d */
    const Texture* texture;      /* 0x30 */
    FVec2 scale;                 /* 0x34 */
    FVec2 uvScale;               /* 0x3c */
    FVec2 offset;                /* 0x44 */
    FVec2 uvOffset;              /* 0x4c */
    FVec2 clipMin;               /* 0x54 */
    FVec2 clipMax;               /* 0x5c */
    u32 currentBuffer;           /* 0x64 */
    Vertex* vertices;            /* 0x68 */
    VertexBuffer* buffers[3];    /* 0x6c: bufferCount of them are used */

    PrimitiveBuffer(u32 bytes, u32 buffersToMake);
    ~PrimitiveBuffer();
    void SetCoordinateSpace(float width, float height, bool flip, bool rotate);
    void SetCoordinateSpaceUV(float scaleX, float scaleY, float offsetX, float offsetY);
    void SetTexture(const Texture* newTexture);
    Command* CheckNewCommand();
    void SetBlendMode(BlendMode mode);
    void SetPrimType(PrimType type);
    void InitCommand();
    bool Render(bool is3D, bool upload);

    void Print(Font* font, const FVec2& position, float size, u32 colour, const char* format, ...);
    void PrintClip(Font* font, const FVec2& position, float size, u32 colour, const char* format, ...);
    static void PrintExtent(FVec2* outSize, Font* font, float size, const char* text);
    static void PrintExtent(FVec2* outSize, FreeTypeFont* font, int size, const char* text);
    void Print(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour, u32 align,
               const char* format, ...);
    void Print(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour, const char* format, ...);
    void PrintClip(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour, u32 align,
                   const char* format, ...);
    void PrintClip(FreeTypeFont* font, const FVec2& position, int size, float scale, u32 colour, const char* format,
                   ...);
    void PrintRotate(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees, u32 colour,
                     u32 align, const char* format, ...);
    void PrintRotate(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees, u32 colour,
                     const char* format, ...);
    void PrintRotateClip(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees, u32 colour,
                         u32 align, const char* format, ...);
    void PrintRotateClip(FreeTypeFont* font, const FVec2& position, int size, float scale, float degrees, u32 colour,
                         const char* format, ...);
    void PrintCircle(FreeTypeFont* font, const FVec2& centre, int size, float scale, float startDegrees, float radius,
                     bool inside, u32 colour, const char* format, ...);
    void Print(Font* font, const FVec2& position, float size, u32 colour, u32 align, const char* format, ...);
    void PrintClip(Font* font, const FVec2& position, float size, u32 colour, u32 align, const char* format, ...);

    void SetClip(const FVec2& topLeft, const FVec2& bottomRight) {
        clipMin = topLeft;
        clipMax = bottomRight;
    }
    /** Nothing is drawn outside of this rectangle by the functions with Clip in their name. */
    void SetClip(float minX, float minY, float maxX, float maxY) {
        clipMin.x = minX;
        clipMin.y = minY;
        clipMax.x = maxX;
        clipMax.y = maxY;
    }

    Command* GetCommand() { return (Command*)&vertices[command]; }

    void AddLine(const FVec2& from, const FVec2& to, u32 colour) {
        SetPrimType(PRIM_LINES);
        Vertex* vertex = &vertices[vertexCount];
        Command* current = GetCommand();
        vertex[0].Set(from.x, from.y, 0.0f, 0.0f, colour);
        vertex[1].Set(to.x, to.y, 0.0f, 0.0f, colour);
        current->vertexCount += 2;
        vertexCount += 2;
    }

    EMIT void AddTriangle(const FVec2& p0, const FVec2& p1, const FVec2& p2, u32 colour0, u32 colour1, u32 colour2) {
        SetPrimType(PRIM_TRIANGLES);
        Vertex* vertex = &vertices[vertexCount];
        Command* current = GetCommand();
        vertex[0].Set(p0.x, p0.y, 0.0f, 0.0f, colour0);
        vertex[1].Set(p2.x, p2.y, 0.0f, 0.0f, colour2);
        vertex[2].Set(p1.x, p1.y, 0.0f, 0.0f, colour1);
        current->vertexCount += 3;
        vertexCount += 3;
    }

    EMIT void AddTriangle(const FVec2& p0, const FVec2& p1, const FVec2& p2, const FVec2& uv0, const FVec2& uv1,
                          const FVec2& uv2, u32 colour0, u32 colour1, u32 colour2) {
        SetPrimType(PRIM_TRIANGLES);
        Vertex* vertex = &vertices[vertexCount];
        Command* current = GetCommand();
        vertex[0].Set(p0.x, p0.y, uv0.x, uv0.y, colour0);
        vertex[1].Set(p2.x, p2.y, uv2.x, uv2.y, colour2);
        vertex[2].Set(p1.x, p1.y, uv1.x, uv1.y, colour1);
        current->vertexCount += 3;
        vertexCount += 3;
    }

    void AddQuad(const FVec2& p0, const FVec2& p1, const FVec2& p2, const FVec2& p3, const FVec2& uv0,
                 const FVec2& uv1, const FVec2& uv2, const FVec2& uv3, u32 colour0, u32 colour1, u32 colour2,
                 u32 colour3) {
        AddTriangle(p0, p1, p2, uv0, uv1, uv2, colour0, colour1, colour2);
        AddTriangle(p2, p3, p0, uv2, uv3, uv0, colour2, colour3, colour0);
    }

    void AddQuad(const FVec2& p0, const FVec2& p1, const FVec2& p2, const FVec2& p3, u32 colour0, u32 colour1,
                 u32 colour2, u32 colour3) {
        AddTriangle(p0, p1, p2, colour0, colour1, colour2);
        AddTriangle(p2, p3, p0, colour2, colour3, colour0);
    }

    /** An upright rectangle, cut off at the clip rectangle. */
    EMIT void AddQuadClipFast(FVec2 topLeft, FVec2 bottomRight, FVec2 uv0, FVec2 uv1, u32 colour0, u32 colour1,
                              u32 colour2, u32 colour3) {
        if (topLeft.x > clipMax.x)
            return;
        if (bottomRight.x < clipMin.x)
            return;
        if (topLeft.y >= clipMax.y)
            return;
        if (bottomRight.y <= clipMin.y)
            return;
        if (!(topLeft.x >= clipMin.x && topLeft.y >= clipMin.y && bottomRight.x < clipMax.x &&
              bottomRight.y < clipMax.y)) {
            float uvWidth = uv1.x - uv0.x;
            float width = bottomRight.x - topLeft.x;
            float uvHeight = uv1.y - uv0.y;
            float height = bottomRight.y - topLeft.y;
            if (topLeft.x < clipMin.x) {
                uv0.x += uvWidth * ((clipMin.x - topLeft.x) / width);
                topLeft.x = clipMin.x;
            }
            if (bottomRight.x >= clipMax.x) {
                uv1.x -= uvWidth * ((bottomRight.x - clipMax.x) / width);
                bottomRight.x = clipMax.x;
            }
            if (topLeft.y < clipMin.y) {
                uv0.y += uvHeight * ((clipMin.y - topLeft.y) / height);
                topLeft.y = clipMin.y;
            }
            if (bottomRight.y >= clipMax.y) {
                uv1.y -= uvHeight * ((bottomRight.y - clipMax.y) / height);
                bottomRight.y = clipMax.y;
            }
        }
        AddQuad(topLeft, FVec2(bottomRight.x, topLeft.y), bottomRight, FVec2(topLeft.x, bottomRight.y), uv0,
                FVec2(uv1.x, uv0.y), uv1, FVec2(uv0.x, uv1.y), colour0, colour1, colour2, colour3);
    }

    EMIT void AddQuadClip(const FVec2& p0, const FVec2& p1, const FVec2& p2, const FVec2& p3, const FVec2& uv0,
                          const FVec2& uv1, const FVec2& uv2, const FVec2& uv3, u32 colour) {
        const FVec2* positions;
        const FVec2* uvs;
        int count = ClipTri(p0, p1, p3, positions, uv0, uv1, uv3, uvs);
        for (int i = 0; i < count; i++)
            AddTriangle(positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2], uvs[i * 3], uvs[i * 3 + 1],
                        uvs[i * 3 + 2], colour, colour, colour);
        count = ClipTri(p1, p2, p3, positions, uv1, uv2, uv3, uvs);
        for (int i = 0; i < count; i++)
            AddTriangle(positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2], uvs[i * 3], uvs[i * 3 + 1],
                        uvs[i * 3 + 2], colour, colour, colour);
    }

    /** Cuts a triangle off at the clip rectangle. Returns how many triangles are left.
     *  ORIGINAL BEHAVIOR: the results are not set when nothing is left after the first three edges. */
    EMIT int ClipTri(const FVec2& p0, const FVec2& p1, const FVec2& p2, const FVec2*& outPositions, const FVec2& uv0,
                     const FVec2& uv1, const FVec2& uv2, const FVec2*& outUvs) {
        static FVec2 posA[48];
        static FVec2 posB[48];
        static FVec2 uvA[48];
        static FVec2 uvB[48];
        int countA = ClipTri(clipMin.x, false, false, p0, p1, p2, posA, uv0, uv1, uv2, uvA);
        if (countA == 0)
            return 0;
        int countB = 0;
        for (int i = 0; i < countA; i++)
            countB += ClipTri(clipMax.x, true, false, posA[i * 3], posA[i * 3 + 1], posA[i * 3 + 2], &posB[countB * 3],
                              uvA[i * 3], uvA[i * 3 + 1], uvA[i * 3 + 2], &uvB[countB * 3]);
        if (countB == 0)
            return 0;
        countA = 0;
        for (int i = 0; i < countB; i++)
            countA += ClipTri(clipMin.y, false, true, posB[i * 3], posB[i * 3 + 1], posB[i * 3 + 2], &posA[countA * 3],
                              uvB[i * 3], uvB[i * 3 + 1], uvB[i * 3 + 2], &uvA[countA * 3]);
        if (countA == 0)
            return 0;
        countB = 0;
        for (int i = 0; i < countA; i++)
            countB += ClipTri(clipMax.y, true, true, posA[i * 3], posA[i * 3 + 1], posA[i * 3 + 2], &posB[countB * 3],
                              uvA[i * 3], uvA[i * 3 + 1], uvA[i * 3 + 2], &uvB[countB * 3]);
        outPositions = posB;
        outUvs = uvB;
        return countB;
    }

    /** Cuts a triangle off at one edge of the clip rectangle. Returns how many are left: 0, 1 or 2. */
    EMIT int ClipTri(float limit, bool isMax, bool vertical, const FVec2& p0, const FVec2& p1, const FVec2& p2,
                     FVec2* outPositions, const FVec2& uv0, const FVec2& uv1, const FVec2& uv2, FVec2* outUvs) {
        float c0, c1, c2;
        if (vertical) {
            c0 = p0.y;
            c1 = p1.y;
            c2 = p2.y;
        } else {
            c0 = p0.x;
            c1 = p1.x;
            c2 = p2.x;
        }
        bool out0 = (c0 < limit) ^ isMax;
        bool out1 = (c1 < limit) ^ isMax;
        bool out2 = (c2 < limit) ^ isMax;
        if (out0 == true && out1 == true && out2 == true)
            return 0;
        if (!out0 && !out1 && !out2) {
            outPositions[0] = p0;
            outPositions[1] = p1;
            outPositions[2] = p2;
            outUvs[0] = uv0;
            outUvs[1] = uv1;
            outUvs[2] = uv2;
            return 1;
        }

        /* The corner that is alone on its side of the edge, the one after it and the one before it. */
        const FVec2 *alone, *next, *previous, *uvAlone, *uvNext, *uvPrevious;
        bool aloneInside;
        if (out0 == true) {
            if (out2 == true) {
                alone = &p1, next = &p2, previous = &p0;
                uvAlone = &uv1, uvNext = &uv2, uvPrevious = &uv0;
                aloneInside = true;
            } else if (out1 == true) {
                alone = &p2, next = &p0, previous = &p1;
                uvAlone = &uv2, uvNext = &uv0, uvPrevious = &uv1;
                aloneInside = true;
            } else {
                alone = &p0, next = &p1, previous = &p2;
                uvAlone = &uv0, uvNext = &uv1, uvPrevious = &uv2;
                aloneInside = false;
            }
        } else if (out1 == true) {
            if (out2 == true) {
                alone = &p0, next = &p1, previous = &p2;
                uvAlone = &uv0, uvNext = &uv1, uvPrevious = &uv2;
                aloneInside = true;
            } else {
                alone = &p1, next = &p2, previous = &p0;
                uvAlone = &uv1, uvNext = &uv2, uvPrevious = &uv0;
                aloneInside = false;
            }
        } else {
            alone = &p2, next = &p0, previous = &p1;
            uvAlone = &uv2, uvNext = &uv0, uvPrevious = &uv1;
            aloneInside = false;
        }
        if (aloneInside) {
            CutEdge(limit, vertical, *alone, *next, *uvAlone, *uvNext, outPositions[0], outUvs[0]);
            CutEdge(limit, vertical, *alone, *previous, *uvAlone, *uvPrevious, outPositions[1], outUvs[1]);
            outPositions[2] = *alone;
            outUvs[2] = *uvAlone;
            return 1;
        }
        CutEdge(limit, vertical, *next, *alone, *uvNext, *uvAlone, outPositions[0], outUvs[0]);
        outPositions[1] = *next;
        outUvs[1] = *uvNext;
        CutEdge(limit, vertical, *previous, *alone, *uvPrevious, *uvAlone, outPositions[2], outUvs[2]);
        outPositions[3] = outPositions[2];
        outUvs[3] = outUvs[2];
        outPositions[4] = *next;
        outUvs[4] = *uvNext;
        outPositions[5] = *previous;
        outUvs[5] = *uvPrevious;
        return 2;
    }
};
