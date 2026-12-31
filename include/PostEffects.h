#pragma once
#include "types.h"

class Texture;
class VertexBuffer;

/** The glow around bright parts (bloom). ORIGINAL BEHAVIOR: Init is empty in the Android build, so nothing ever sets
 *  g_bPostEffectsInitialised, and all of this is skipped. */
namespace PostEffects {
extern float g_bloomScale, g_exposureRate, g_luminanceRecip, g_luminanceMin, g_luminanceBase, g_kernelSize;
extern float g_luminanceScale;
extern u32 g_bindingBloomComp, g_bindingBloomGate, g_bindingBloomBlur, g_bindingCopy;
extern VertexBuffer* g_pVBQuad[16];
extern int g_vbQuadAt, g_currentLumFrame;
extern bool g_bPostEffectsInitialised;
extern Texture *g_pTexDownSample2, *g_pTexDownSample4, *g_pTexDownSample8, *g_pTexDownSample16, *g_pTexLuminance[3];
extern Texture *g_pTexBlurVertical, *g_pTexBlurHorizontal;
extern u8 g_lumSamples[64 * 4];

void SetBloomParams(float bloomScale, float exposureRate, float luminanceRecip, float luminanceMin,
                    float luminanceBase, float kernelSize);
void Init();
void ResizeBuffers(int width, int height);
void Gate(Texture* source, Texture* target);
void Blur(const FVec2& direction, Texture* source, Texture* target);
void Copy(Texture* source, Texture* target);
void Comp(Texture* source, Texture* bloom, Texture* target);
void RenderBloom(Texture* source, bool enabled);
}
