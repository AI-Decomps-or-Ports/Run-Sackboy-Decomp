#pragma once
#include "types.h"

typedef unsigned long long u64;
class Font;
class PrimitiveBuffer;

/** One measured piece of work in a frame. Nothing in the released game records any. */
struct CpuProfileObject {
    enum { MAX_OBJECTS = 32 };

    int unknown0;            /* 0x0: never read; -1 at the start */
    u64 start;               /* 0x8, in the units of Resource::GetTime */
    u64 end;                 /* 0x10 */
    const char* name;        /* 0x18 */

    CpuProfileObject() : unknown0(-1), start(0), end(0), name("") {}

    static CpuProfileObject g_profileObjects[MAX_OBJECTS];
    static u32 g_profileCount;

    /* The slowest frame of the last 60. */
    static CpuProfileObject g_profileObjectsWorst[MAX_OBJECTS];
    static u32 g_profileCountWorst;
    static u64 g_profileFrameStartWorst;
    static u64 g_profileTimeWorst;
    static u32 g_profileDisplayTimeWorst;
};

void CpuProfileRenderAndReset(const FVec2& position, Font* font, PrimitiveBuffer* buffer, bool enabled);
