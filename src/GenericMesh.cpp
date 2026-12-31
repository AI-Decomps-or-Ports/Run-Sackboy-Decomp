#include "GenericMesh.h"

#include <math.h>
#include <string.h>

FVec3 g_specTint(0.1f, 0.1f, 0.3f);
float g_specBoost = 1.0f;
bool g_bEnableShadowMaps;

/** Loads the files that have arrived; at most one model each time. */
void GenericModel::UpdateAsync() {
    GenericModel* following = g_pFirstPending;
    while (GenericModel* model = following) {
        following = model->next;
        if (AsyncFile::IsReady(model->request)) {
            Pak::File file(AsyncFile::GetData(model->request), AsyncFile::GetSize(model->request));
            if (model->filePosition == -1)
                model->filePosition = 0;
            model->Init(&file);
            if (!model->pending) {
                AsyncFile::Release(model->request);
                model->RemoveFromPending();
            }
            break;
        }
    }
}

bool GenericMesh::NameContains(const char* text) {
    int length = strlen(text);
    int nameLength = name.length();
    bool found = false;
    if (nameLength >= length) {
        for (int start = 0; start <= nameLength - length; start++) {
            found = true;
            for (int i = start; i < start + length; i++) {
                if (name[i] != text[i - start]) {
                    found = false;
                    break;
                }
            }
            if (found)
                break;
        }
    }
    return found;
}

void SetSpecularLutValues(const FVec3& tint, float boost) {
    g_specTint = tint;
    g_specBoost = boost;
}

void EnableShadowMap(bool enable) { g_bEnableShadowMaps = enable; }

bool GetEnableShadowMap() { return g_bEnableShadowMaps; }

static inline float Smaller(float a, float b) { return a > b ? b : a; }

/** Turns 0..255 into a byte; larger numbers become 255. */
static inline u8 ToByte(float value) {
    u8 byte = (u8)value;
    if (value > 255.0f)
        byte = 255;
    return byte;
}

/** Makes the texture that shaders use to look up how much a surface shines. */
Texture* CreateSpecularLUT(const FVec4& colour, float power) {
    Texture* texture = new Texture(64, 1, false, 0, 0, -1, false);
    u32 pixels[64];
    for (int i = 0; i < 64; i++) {
        float shine = i / 63.0f * 2.0f;
        float square = shine * shine;
        float r = g_specTint.x * square, g = g_specTint.y * square, b = g_specTint.z * square;
        float boost = powf(shine, power) * g_specBoost;
        r = Smaller(r * 255.0f, 255.0f) + colour.x * boost * 255.0f;
        g = Smaller(g * 255.0f, 255.0f) + colour.y * boost * 255.0f;
        b = Smaller(b * 255.0f, 255.0f) + colour.z * boost * 255.0f;
        u8* pixel = (u8*)&pixels[i];
        pixel[0] = ToByte(r);
        pixel[1] = ToByte(g);
        pixel[2] = ToByte(b);
        pixel[3] = 255;
    }
    texture->SetData(pixels);
    texture->SetWrapU(false);
    texture->SetWrapV(false);
    return texture;
}

void GenericMesh::Enable(Shaders::ProgramName program, int frame, int nextFrame, int frame2, int nextFrame2) {
    int frameSize = vertexBuffer->stride * vertexCount;
    vertexBuffer->Enable(0, bindings[0][program], frameSize * frame);
    if (nextFrame >= 0) {
        vertexBuffer->Enable(1, bindings[1][program], frameSize * nextFrame);
        if (frame2 >= 0) {
            vertexBuffer->Enable(2, bindings[2][program], frameSize * frame2);
            if (nextFrame2 >= 0)
                vertexBuffer->Enable(3, bindings[3][program], frameSize * nextFrame2);
        }
    }
    indexBuffer->Enable();
}
