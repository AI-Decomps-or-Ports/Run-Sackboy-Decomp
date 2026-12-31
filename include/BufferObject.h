#pragma once
#include "types.h"
#include <string.h>

/** A block of memory on the graphics card, with a copy in main memory. */
class BufferObject {
public:
    /* 0x0: virtual functions */
    BufferObject* next;      /* 0x4 */
    BufferObject* prev;      /* 0x8 */
    void* data;              /* 0xc */
    bool isDynamic;          /* 0x10 */
    bool isLost;             /* 0x11: the graphics context went away */
    u32 id;                  /* 0x14 */
    u32 size;                /* 0x18 */
    u32 target;              /* 0x1c: GL_ARRAY_BUFFER or GL_ELEMENT_ARRAY_BUFFER */

    static BufferObject* m_pFirst;

    BufferObject(u32 target, u32 size, bool dynamic, void* data);
    virtual ~BufferObject();
    void Enable();
    void Disable();
    void* Lock();
    void Unlock();
    /** Sends new contents; source has to be as big as the buffer. */
    void Fill(const void* source) {
        void* copy = Lock();
        if (copy) {
            memcpy(copy, source, size);
            Unlock();
        }
    }
    void Lost();
    void Restore();
    static void AllLost();
    static void RestoreAll();
};

/** The type of one vertex attribute; four bits each in VertexBuffer::format. */
enum VertexAttributeType {
    VERTEX_FLOAT1,
    VERTEX_FLOAT2,
    VERTEX_FLOAT3,
    VERTEX_FLOAT4,
    VERTEX_UBYTE4N
};

class VertexBuffer : public BufferObject {
public:
    u16 attributeCount;      /* 0x20 */
    u16 stride;              /* 0x22 */
    u32 format;              /* 0x24 */

    VertexBuffer(u32 size, bool dynamic, void* data);
    virtual ~VertexBuffer();
    /** binding: the shader's number for each attribute, four bits each, 15 for "not used". */
    void Enable(int unused, unsigned long binding, u32 offset);
    void Disable();
};

class IndexBuffer : public BufferObject {
public:
    IndexBuffer(u32 size, bool dynamic, void* data);
    virtual ~IndexBuffer();
    void Enable();
};
