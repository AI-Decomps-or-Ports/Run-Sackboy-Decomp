#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

struct FVec2 { float x, y; };
struct FVec3 { float x, y, z; };
struct FVec4 { float x, y, z, w; };
struct Matrix44 { float m[4][4]; };

/** Bytes of a class that no matched function has explained yet. */
#define UNKNOWN(from, to) char unknown_##from[to - from]
