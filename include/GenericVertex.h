#pragma once
#include "VertexFormat.h"

/* The kinds of vertices that a GenericMesh can have. The ones with "Blend" and "2" are the same data once more, under the names
 * that shaders use for the second, third and fourth frame of a blend. */

struct GenericVertexPN {
    VERTEX_FORMAT_BEGIN
    VERTEX_FIELD(FVec3, position)
    VERTEX_FIELD(FVec3, normal)
    VERTEX_FORMAT_END
};

struct GenericVertexPNT {
    VERTEX_FORMAT_BEGIN
    VERTEX_FIELD(FVec3, position)
    VERTEX_FIELD(FVec3, normal)
    VERTEX_FIELD(FVec2, texcoord)
    VERTEX_FORMAT_END
};

#define GENERIC_VERTEX_PLT(NAME, POSITION, COLOR, TEXCOORD) \
    struct NAME { \
        VERTEX_FORMAT_BEGIN \
        VERTEX_FIELD(FVec3, POSITION) \
        VERTEX_FIELD(UBNVec4, COLOR) \
        VERTEX_FIELD(FVec2, TEXCOORD) \
        VERTEX_FORMAT_END \
    };
GENERIC_VERTEX_PLT(GenericVertexPLT, position, color, texcoord)
GENERIC_VERTEX_PLT(GenericVertexBlendPLT, position1, color1, texcoord1)
GENERIC_VERTEX_PLT(GenericVertex2PLT, position2, color2, texcoord2)
GENERIC_VERTEX_PLT(GenericVertexBlend2PLT, position3, color3, texcoord3)

/** Compressed: two groups of four bytes. */
#define GENERIC_VERTEX_COMPRESSED(NAME, FIRST, SECOND) \
    struct NAME { \
        VERTEX_FORMAT_BEGIN \
        VERTEX_FIELD(UBNVec4, FIRST) \
        VERTEX_FIELD(UBNVec4, SECOND) \
        VERTEX_FORMAT_END \
    };
GENERIC_VERTEX_COMPRESSED(GenericVertexPLTC, positionalpha, texcoord)
GENERIC_VERTEX_COMPRESSED(GenericVertexBlendPLTC, positionalpha1, texcoord1)
GENERIC_VERTEX_COMPRESSED(GenericVertex2PLTC, positionalpha2, texcoord2)
GENERIC_VERTEX_COMPRESSED(GenericVertexBlend2PLTC, positionalpha3, texcoord3)
GENERIC_VERTEX_COMPRESSED(GenericVertexPNTC, positionnx, texcoordnynz)
GENERIC_VERTEX_COMPRESSED(GenericVertexBlendPNTC, positionnx1, texcoordnynz1)
GENERIC_VERTEX_COMPRESSED(GenericVertex2PNTC, positionnx2, texcoordnynz2)
GENERIC_VERTEX_COMPRESSED(GenericVertexBlend2PNTC, positionnx3, texcoordnynz3)
