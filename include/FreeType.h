#pragma once
#include "types.h"

/* The few parts of the FreeType library that the game uses. */
struct FT_LibraryRec;
struct FT_GlyphRec;
typedef FT_LibraryRec* FT_Library;
typedef FT_GlyphRec* FT_Glyph;

struct FT_Vector {
    long x, y;
};

struct FT_BBox {
    long xMin, yMin, xMax, yMax;
};

/** Positions are in 1/64 of a pixel. */
struct FT_GlyphSlotRec {
    UNKNOWN(0x0, 0x40);
    FT_Vector advance;   /* 0x40 */
};

struct FT_SizeRec {
    UNKNOWN(0x0, 0x20);
    long height;         /* 0x20: of a line of text */
};

struct FT_FaceRec {
    UNKNOWN(0x0, 0x8);
    long faceFlags;      /* 0x8 */
    UNKNOWN(0xc, 0x54);
    FT_GlyphSlotRec* glyph;  /* 0x54 */
    FT_SizeRec* size;    /* 0x58 */
};
typedef FT_FaceRec* FT_Face;

enum { FT_FACE_FLAG_KERNING = 0x40, FT_GLYPH_BBOX_PIXELS = 3 };

extern "C" {
int FT_Init_FreeType(FT_Library* library);
int FT_New_Memory_Face(FT_Library library, const u8* data, long size, long index, FT_Face* outFace);
int FT_Set_Pixel_Sizes(FT_Face face, u32 width, u32 height);
u32 FT_Get_Char_Index(FT_Face face, u32 character);
int FT_Get_Kerning(FT_Face face, u32 left, u32 right, u32 mode, FT_Vector* outKerning);
int FT_Load_Glyph(FT_Face face, u32 glyph, int flags);
int FT_Get_Glyph(FT_GlyphSlotRec* slot, FT_Glyph* outGlyph);
void FT_Glyph_Get_CBox(FT_Glyph glyph, u32 mode, FT_BBox* outBox);
void FT_Done_Glyph(FT_Glyph glyph);
}
