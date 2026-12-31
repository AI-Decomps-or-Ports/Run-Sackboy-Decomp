#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

struct FVec1 { float x; };
struct FVec2 { float x, y; };
struct FVec3 { float x, y, z; };
struct FVec4 { float x, y, z, w; };
/** Four 0..255 numbers that stand for 0..1. */
struct UBNVec4 { u8 x, y, z, w; };
struct Matrix44 { float m[4][4]; };

/** Bytes of a class that no matched function has explained yet. */
#define UNKNOWN(from, to) char unknown_##from[to - from]
