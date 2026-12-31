#include "CpuProfile.h"

#include "PrimitiveBuffer.h"

namespace Resource {
float GetTimeInSeconds(u64 time);
}

CpuProfileObject CpuProfileObject::g_profileObjects[MAX_OBJECTS];
u32 CpuProfileObject::g_profileCount;
CpuProfileObject CpuProfileObject::g_profileObjectsWorst[MAX_OBJECTS];
u32 CpuProfileObject::g_profileCountWorst;
u64 CpuProfileObject::g_profileFrameStartWorst;
u64 CpuProfileObject::g_profileTimeWorst;
u32 CpuProfileObject::g_profileDisplayTimeWorst;

/** 300 units are one frame at 60 frames per second. */
static inline float GetLength(u64 time) { return Resource::GetTimeInSeconds(time) * 60.0f * 300.0f; }

static inline void AddBar(PrimitiveBuffer* buffer, const FVec2& position, float start, float length, float top, u32 colour) {
    float left = position.x + start;
    float right = position.x + (length + start);
    float upper = position.y + top;
    float lower = position.y + 15.0f;
    buffer->AddQuad(FVec2(left, upper), FVec2(right, upper), FVec2(right, lower), FVec2(left, lower), colour, colour, colour, colour);
}

/** Draws a bar for each piece of work, with its name and time, and yellow bars for the slowest frame of late. Two lines
    mark the beginning and the end of a frame. */
void CpuProfileRenderAndReset(const FVec2& position, Font* font, PrimitiveBuffer* buffer, bool enabled) {
    if (font && buffer && enabled) {
        u64 frameStart = CpuProfileObject::g_profileObjects[0].start;
        u32 count = CpuProfileObject::g_profileCount;
        float height = count * 20.0f + 8.0f;
        buffer->AddLine(position + FVec2(250.0f, 8.0f), position + FVec2(250.0f, height), 0xffffffff);
        buffer->AddLine(position + FVec2(550.0f, 8.0f), position + FVec2(550.0f, height), 0xffffffff);

        FVec2 pen = position + FVec2(250.0f, 8.0f);
        buffer->SetTexture(0);
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_NONE);
        if (count == 0)
            frameStart = 0;
        u64 frameEnd = frameStart;
        for (u32 i = 0; i < CpuProfileObject::g_profileCount; i++) {
            const CpuProfileObject& object = CpuProfileObject::g_profileObjects[i];
            float length = GetLength(object.end - object.start);
            float start = GetLength(object.start - frameStart);
            AddBar(buffer, pen, start, length, 0.0f, 0xffff0000);
            pen.y += 20.0f;
            if (object.end > frameEnd)
                frameEnd = object.end;
        }

        pen = position;
        for (u32 i = 0; i < CpuProfileObject::g_profileCount; i++) {
            const CpuProfileObject& object = CpuProfileObject::g_profileObjects[i];
            float seconds = Resource::GetTimeInSeconds(object.end - object.start);
            buffer->Print(font, pen, 0.75f, 0xffffffff, "%s", object.name);
            buffer->Print(font, pen + FVec2(150.0f, 0.0f), 0.75f, 0xffffffff, "%.2fms", seconds * 1000.0f);
            pen.y += 20.0f;
        }

        if (CpuProfileObject::g_profileDisplayTimeWorst)
            CpuProfileObject::g_profileDisplayTimeWorst--;
        else
            CpuProfileObject::g_profileTimeWorst = 0;
        u64 time = frameEnd - frameStart;
        if (time > CpuProfileObject::g_profileTimeWorst) {
            CpuProfileObject::g_profileDisplayTimeWorst = 60;
            CpuProfileObject::g_profileFrameStartWorst = frameStart;
            CpuProfileObject::g_profileTimeWorst = time;
            CpuProfileObject::g_profileCountWorst = CpuProfileObject::g_profileCount;
            for (u32 i = 0; i < CpuProfileObject::g_profileCount; i++)
                CpuProfileObject::g_profileObjectsWorst[i] = CpuProfileObject::g_profileObjects[i];
        }

        pen = position + FVec2(250.0f, 8.0f);
        buffer->SetTexture(0);
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_NONE);
        for (u32 i = 0; i < CpuProfileObject::g_profileCountWorst; i++) {
            const CpuProfileObject& object = CpuProfileObject::g_profileObjectsWorst[i];
            float length = GetLength(object.end - object.start);
            float start = GetLength(object.start - CpuProfileObject::g_profileFrameStartWorst);
            AddBar(buffer, pen, start, length, 11.25f, 0xff00ffff);
            pen.y += 20.0f;
        }
    }
    CpuProfileObject::g_profileCount = 0;
}
