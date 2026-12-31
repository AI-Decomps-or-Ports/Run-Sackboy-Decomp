#include "BufferObject.h"

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdlib.h>
#include <string.h>

BufferObject* BufferObject::m_pFirst;

BufferObject::BufferObject(u32 bufferTarget, u32 bufferSize, bool dynamic, void* initialData) {
    next = m_pFirst;
    prev = NULL;
    m_pFirst = this;
    if (next)
        next->prev = this;
    glGetError();
    glGenBuffers(1, &id);
    glBindBuffer(bufferTarget, id);
    if (dynamic == true)
        glBufferData(bufferTarget, bufferSize, NULL, GL_DYNAMIC_DRAW);
    else
        glBufferData(bufferTarget, bufferSize, initialData, GL_STATIC_DRAW);
    isLost = false;
    isDynamic = dynamic;
    size = bufferSize;
    target = bufferTarget;
    data = malloc(bufferSize);
    if (initialData)
        memcpy(data, initialData, bufferSize);
}

BufferObject::~BufferObject() {
    glDeleteBuffers(1, &id);
    id = 0;
    if (data)
        free(data);
    if (next)
        next->prev = prev;
    if (prev)
        prev->next = next;
    if (m_pFirst == this)
        m_pFirst = next;
}

void BufferObject::Enable() { glBindBuffer(target, id); }
void BufferObject::Disable() { glBindBuffer(target, 0); }

/** Returns the copy in main memory, to be filled and sent with Unlock. */
void* BufferObject::Lock() {
    if (isLost) {
        isLost = false;
        eglGetError();
        glGenBuffers(1, &id);
        glBindBuffer(target, id);
        glBufferData(target, size, NULL, GL_DYNAMIC_DRAW);
    }
    return data;
}

void BufferObject::Unlock() {
    glBindBuffer(target, id);
    glGetError();
    glBindBuffer(target, id);
    glBufferSubData(target, 0, size, data);
}

void BufferObject::Lost() {
    if (!isLost) {
        glBindBuffer(target, 0);
        if (id) {
            glDeleteBuffers(1, &id);
            id = 0;
        }
        isLost = true;
    }
}

void BufferObject::Restore() {
    if (isLost) {
        isLost = false;
        glGetError();
        id = 0;
        glGenBuffers(1, &id);
        glBindBuffer(target, id);
        if (isDynamic)
            glBufferData(target, size, NULL, GL_DYNAMIC_DRAW);
        else
            glBufferData(target, size, data, GL_STATIC_DRAW);
    }
}

void BufferObject::AllLost() {
    for (BufferObject* buffer = m_pFirst; buffer; buffer = buffer->next)
        buffer->Lost();
}

void BufferObject::RestoreAll() {
    for (BufferObject* buffer = m_pFirst; buffer; buffer = buffer->next)
        buffer->Restore();
}

VertexBuffer::VertexBuffer(u32 size, bool dynamic, void* data) : BufferObject(GL_ARRAY_BUFFER, size, dynamic, data) {}
VertexBuffer::~VertexBuffer() { Disable(); }

void VertexBuffer::Disable() {
    for (int i = 0; i < 16; i++)
        glDisableVertexAttribArray(i);
}

struct VertexAttributeInfo {
    u8 componentSize;
    u8 componentCount;
    u8 normalized;
    u32 glType;
};

static const VertexAttributeInfo g_attributeInfo[16] = {
    {4, 1, GL_FALSE, GL_FLOAT},         /* VERTEX_FLOAT1 */
    {4, 2, GL_FALSE, GL_FLOAT},         /* VERTEX_FLOAT2 */
    {4, 3, GL_FALSE, GL_FLOAT},         /* VERTEX_FLOAT3 */
    {4, 4, GL_FALSE, GL_FLOAT},         /* VERTEX_FLOAT4 */
    {1, 4, GL_TRUE, GL_UNSIGNED_BYTE},  /* VERTEX_UBYTE4N */
};

void VertexBuffer::Enable(int unused, unsigned long binding, u32 offset) {
    glBindBuffer(target, id);
    if (binding == 0xffffffff)
        return;
    int attributeOffset = 0;
    for (int i = 0; i < attributeCount; i++) {
        u32 shift = i * 4;
        u32 mask = 15 << shift;
        u32 type = (format & mask) >> shift;
        u32 location = (binding & mask) >> shift;
        if (location == 15) {
            glDisableVertexAttribArray(location);
        } else {
            glVertexAttribPointer(location, g_attributeInfo[type].componentCount, g_attributeInfo[type].glType,
                                  g_attributeInfo[type].normalized, stride, (const void*)(attributeOffset + offset));
            glEnableVertexAttribArray(location);
        }
        attributeOffset += g_attributeInfo[type].componentSize * g_attributeInfo[type].componentCount;
    }
}

IndexBuffer::IndexBuffer(u32 size, bool dynamic, void* data)
    : BufferObject(GL_ELEMENT_ARRAY_BUFFER, size, dynamic, data) {}
IndexBuffer::~IndexBuffer() {}
void IndexBuffer::Enable() { glBindBuffer(target, id); }
