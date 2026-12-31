#pragma once
#include "BufferObject.h"
#include "Shaders.h"
#include "types.h"

/** What VertexBuffer::format says about each type of a vertex's fields. */
template <class T> struct VertexTypeOf;
template <> struct VertexTypeOf<FVec1> { enum { VALUE = VERTEX_FLOAT1 }; };
template <> struct VertexTypeOf<FVec2> { enum { VALUE = VERTEX_FLOAT2 }; };
template <> struct VertexTypeOf<FVec3> { enum { VALUE = VERTEX_FLOAT3 }; };
template <> struct VertexTypeOf<FVec4> { enum { VALUE = VERTEX_FLOAT4 }; };
template <> struct VertexTypeOf<UBNVec4> { enum { VALUE = VERTEX_UBYTE4N }; };

/** Make a function in a vertex structure that describes its fields. It goes through them, and either returns the name of the
 *  wanted one, or (wanted = -1) goes to the end, so that the size, the format and the number of fields are complete.
 *  The names are those of the attributes in the shaders. */
#define VERTEX_FORMAT_BEGIN \
    static const char* _it_format(u16& stride, u32& format, u16& count, int wanted) { \
        stride = 0; \
        format = 0; \
        count = 0;
#define VERTEX_FIELD(TYPE, NAME) \
        if (count == wanted) \
            return #NAME; \
        stride += sizeof(TYPE); \
        format |= VertexTypeOf<TYPE>::VALUE << (count * 4); \
        count++;
#define VERTEX_FORMAT_END \
        return NULL; \
    }

template <class V> inline const char* GetVertexFieldName(int field) {
    u16 stride, count;
    u32 format;
    return V::_it_format(stride, format, count, field);
}

/** The shader's numbers for all fields of the vertex type V, four bits each. */
template <class V> inline u32 GetVertexBinding(Program* program) {
    u16 stride = 0;
    u32 format = 0;
    u16 count = 0;
    V::_it_format(stride, format, count, -1);
    u32 binding = 0;
    for (int i = 0; i < count; i++) {
        int index = program->GetAttributeIndex(GetVertexFieldName<V>(i));
        binding |= (index & 15) << (i * 4);
    }
    return binding;
}

/** Tells a buffer that it holds vertices of the type V. */
template <class V> inline void SetVertexFormat(VertexBuffer* buffer) {
    u16 stride = 0;
    u32 format = 0;
    u16 count = 0;
    V::_it_format(stride, format, count, -1);
    buffer->attributeCount = count;
    buffer->stride = stride;
    buffer->format = format;
}
