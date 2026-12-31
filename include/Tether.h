#pragma once
#include "types.h"

class Texture;

/** A curved strip through control points. */
class BezierMesh {
public:
    bool dirty;          /* 0x0: a point has moved */
    float fatness;       /* 0x4 */
    FVec3 perp;          /* 0x8 */
    FVec4 rgba;          /* 0x14 */
    int segmentCount;    /* 0x24 */
    FVec3* points;       /* 0x28: segmentCount * 3 + 1 of them */
    char* buffer2c;      /* 0x2c, probably the vertices */
    char* buffer30;      /* 0x30, probably more vertex data */

    ~BezierMesh();
    int GetPointCount();
    void SetRgba(const FVec4& value);
    void SetFatness(float value);
    void SetPerp(const FVec3& value);
    void Set(int point, const FVec3& position);
};

/** The string between Sackboy and the menu. */
class Tether {
public:
    UNKNOWN(0x0, 0x4);
    /* How it moves. Their meaning is unknown. */
    float unknown4;      /* 0x4 */
    float unknown8;      /* 0x8 */
    float unknownc;      /* 0xc */
    float unknown10;     /* 0x10 */
    FVec4 rgba;          /* 0x14 */
    FVec3 start;         /* 0x24 */
    UNKNOWN(0x30, 0x6c);
    FVec3 hold;          /* 0x6c */
    UNKNOWN(0x78, 0xd8);
    FVec3 end;           /* 0xd8 */
    UNKNOWN(0xe4, 0x1a4);
    FVec3 startDirection;  /* 0x1a4, probably */
    FVec3 holdDirection;   /* 0x1b0, probably */
    BezierMesh* mesh;    /* 0x1bc */

    ~Tether();
    void SetPhysics(float a, float b, float c, float d) {
        unknown4 = a;
        unknown8 = b;
        unknownc = c;
        unknown10 = d;
    }
    void SetRgba(const FVec4& value);
    const FVec4& GetRgba() const;
    void SetStartPos(const FVec3& position);
    void SetStartPos(const FVec3& position, const FVec3& direction);
    void SetHoldPos(const FVec3& position, const FVec3& direction);
    void SetEndPos(const FVec3& position);
    const FVec3& GetEndPos() const;
};
