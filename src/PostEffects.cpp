#include "PostEffects.h"

#include <GLES2/gl2.h>

#include "BufferObject.h"
#include "Shaders.h"
#include "Texture.h"

namespace Resource {
int GetDevice();
int GetScreenWidth();
int GetScreenHeight();
void SetSystemFramebuffer();
}

namespace PostEffects {
float g_bloomScale = 1.0f, g_exposureRate = 0.05f;
float g_luminanceRecip = 225.0f, g_luminanceMin = 0.75f, g_luminanceBase = 1.0f;
float g_kernelSize = 0.4f, g_luminanceScale = 1.0f;
u32 g_bindingBloomComp, g_bindingBloomGate, g_bindingBloomBlur, g_bindingCopy;
VertexBuffer* g_pVBQuad[16];
int g_vbQuadAt, g_currentLumFrame;
bool g_bPostEffectsInitialised;
Texture *g_pTexDownSample2, *g_pTexDownSample4, *g_pTexDownSample8, *g_pTexDownSample16, *g_pTexLuminance[3];
Texture *g_pTexBlurVertical, *g_pTexBlurHorizontal;
u8 g_lumSamples[64 * 4];

void SetBloomParams(float bloomScale, float exposureRate, float luminanceRecip, float luminanceMin,
                    float luminanceBase, float kernelSize) {
    g_bloomScale = bloomScale;
    g_exposureRate = exposureRate;
    g_luminanceRecip = luminanceRecip;
    g_luminanceMin = luminanceMin;
    g_luminanceBase = luminanceBase;
    g_kernelSize = kernelSize;
}

void Init() {}
void ResizeBuffers(int width, int height) {}

/** Leaves only the bright parts. */
void Gate(Texture* source, Texture* target) {
    if (!g_bPostEffectsInitialised)
        return;
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::POST_EFFECTS_BLOOM_GATE);
    ParamTable* parameters = info->paramTable;
    Program* program = info->program;
    if (target)
        target->BeginFramebuffer(false);
    FVec4 tint(g_luminanceScale, g_luminanceScale, g_luminanceScale, 1.0f);
    parameters->Set(ParamTable::kTint, &tint);
    parameters->Set(ParamTable::kTex, source);
    program->Enable();
    Shaders::SetProgramConstants(info);
    g_pVBQuad[g_vbQuadAt++]->Enable(0, g_bindingBloomGate, 0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    if (target)
        target->EndFramebuffer();
}

void Blur(const FVec2& direction, Texture* source, Texture* target) {
    if (!g_bPostEffectsInitialised)
        return;
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::POST_EFFECTS_BLOOM_BLUR);
    ParamTable* parameters = info->paramTable;
    Program* program = info->program;
    if (target)
        target->BeginFramebuffer(false);
    parameters->Set(ParamTable::kTex, source);
    parameters->Set(ParamTable::kOffset, &direction);
    program->Enable();
    Shaders::SetProgramConstants(info);
    g_pVBQuad[g_vbQuadAt++]->Enable(0, g_bindingBloomBlur, 0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    if (target)
        target->EndFramebuffer();
}

void Copy(Texture* source, Texture* target) {
    if (!g_bPostEffectsInitialised)
        return;
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::POST_EFFECTS_COPY);
    ParamTable* parameters = info->paramTable;
    Program* program = info->program;
    bool hasTarget = false;
    if (target) {
        target->BeginFramebuffer(false);
        hasTarget = true;
    }
    parameters->Set(ParamTable::kTex, source);
    program->Enable();
    Shaders::SetProgramConstants(info);
    g_pVBQuad[g_vbQuadAt++]->Enable(0, g_bindingCopy, 0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    if (hasTarget == true)
        target->EndFramebuffer();
}

/** Puts the picture and the glow together. */
void Comp(Texture* source, Texture* bloom, Texture* target) {
    if (!g_bPostEffectsInitialised)
        return;
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::POST_EFFECTS_BLOOM_COMPOSITE);
    ParamTable* parameters = info->paramTable;
    Program* program = info->program;
    if (target)
        target->BeginFramebuffer(false);
    FVec2 offset(0.5f / Resource::GetScreenWidth(), 0.5f / Resource::GetScreenHeight());
    FVec4 tint(g_luminanceScale, g_luminanceScale, g_luminanceScale, g_bloomScale);
    parameters->Set(ParamTable::kTint, &tint);
    parameters->Set(ParamTable::kTex, source);
    parameters->Set(ParamTable::kBloom, bloom);
    parameters->Set(ParamTable::kOffset, &offset);
    program->Enable();
    Shaders::SetProgramConstants(info);
    g_pVBQuad[g_vbQuadAt++]->Enable(0, g_bindingBloomComp, 0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    if (target)
        target->EndFramebuffer();
}

/** Draws the picture on the screen, with the glow if enabled. Also adapts the brightness, from an 8 x 8 copy of an earlier
 *  picture. */
void RenderBloom(Texture* source, bool enabled) {
    if (!g_bPostEffectsInitialised)
        return;
    g_vbQuadAt = 0;
    if (enabled == true) {
        g_pTexLuminance[g_currentLumFrame]->BeginFramebuffer(false);
        int frame = g_currentLumFrame;
        glReadPixels(0, 0, 8, 8, GL_RGBA, GL_UNSIGNED_BYTE, g_lumSamples);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        int nextFrame = (frame + 1) % 3;
        if (Resource::GetDevice() == 16) {
            Copy(source, g_pTexDownSample4);
        } else {
            Copy(source, g_pTexDownSample2);
            Copy(g_pTexDownSample2, g_pTexDownSample4);
        }
        Gate(g_pTexDownSample4, g_pTexDownSample8);
        Copy(g_pTexDownSample8, g_pTexDownSample16);
        Copy(g_pTexDownSample4, g_pTexLuminance[g_currentLumFrame]);
        float texelU = 1.0f / g_pTexBlurHorizontal->GetWidth();
        float texelV = 1.0f / g_pTexBlurHorizontal->GetHeight();
        FVec2 first(-g_kernelSize * texelU, -g_kernelSize * texelV);
        Blur(first, g_pTexDownSample8, g_pTexBlurHorizontal);
        FVec2 second(-texelU * g_kernelSize, texelV * g_kernelSize);
        Blur(second, g_pTexBlurHorizontal, g_pTexBlurVertical);
        Resource::SetSystemFramebuffer();
        Comp(source, g_pTexBlurVertical, NULL);
        g_currentLumFrame = nextFrame;
        int sum = 0;
        const u8* sample = g_lumSamples;
        for (int i = 0; i < 64; i++) {
            sum += sample[0] >> 2;
            sum += sample[0] >> 4;
            sum += sample[1] >> 3;
            sum += sample[1] >> 1;
            sum += sample[2] >> 5;
            sum += sample[2] >> 4;
            /* ORIGINAL BEHAVIOR: three bytes for each pixel, although they were read with four. */
            sample += 3;
        }
        float average = sum >> 6;
        g_luminanceScale += (g_luminanceBase - average / g_luminanceRecip - g_luminanceScale) * g_exposureRate;
        if (g_luminanceScale < g_luminanceMin)
            g_luminanceScale = g_luminanceMin;
    } else {
        Resource::SetSystemFramebuffer();
        glDisable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        Copy(source, NULL);
    }
}
}
