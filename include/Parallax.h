#pragma once
#include "types.h"

class Texture;
class VertexBuffer;

/** The background: four pictures at different distances, drawn on one big rectangle. */
class Parallax {
public:
    enum { LAYER_COUNT = 4 };

    Texture* textures[LAYER_COUNT];  /* 0x0 */
    int requests[LAYER_COUNT];       /* 0x10: AsyncFile requests of the pictures */
    VertexBuffer* buffers[3];        /* 0x20: used in turn */
    int currentBuffer;               /* 0x2c */
    float scales[LAYER_COUNT];       /* 0x30: pictures per ten units, for each layer */
    float aspect;                    /* 0x40: height of a picture divided by its width */

    static bool g_bInitialised;
    static u32 g_binding;

    static void Init();
    Parallax(const char* theme, bool alternative);
    ~Parallax();
    void CheckInitTextures();
    void AddVertex(const FVec3& position, const FVec3& eye, float scroll0, float scroll1, float scroll2, float scroll3);
    void Render(const Matrix44& view, const FVec3& eye, float scroll0, float scroll1, float scroll2, float scroll3);
};
