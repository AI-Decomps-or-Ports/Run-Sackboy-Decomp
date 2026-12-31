#include "Tether.h"

#include <GLES2/gl2.h>

#include "BufferObject.h"
#include "GenericMesh.h"
#include "Shaders.h"
#include "Vectormath.h"

bool BezierMesh::g_bInitialised;
u32 BezierMesh::g_binding;
VertexBuffer* BezierMesh::g_pVB;

/** A point of the strip that every segment is drawn with. */
struct BezierVertex {
    FVec4 bezier;        /* how much each of the four control points counts here */
    FVec3 hodograph;     /* the same for the direction of the curve */
    UBNVec4 texcoord;
};

enum { CURVE_STEPS = 16 };

void BezierMesh::Init() {
    if (g_bInitialised)
        return;
    g_bInitialised = true;
    Program* program = Shaders::GetProgram(Shaders::BEZIER_TEX_3D)->program;
    u32 binding = program->GetAttributeIndex("coeffB") & 15;
    binding |= (program->GetAttributeIndex("coeffH") & 15) << 4;
    binding |= (program->GetAttributeIndex("texcoord") & 15) << 8;
    g_binding = binding;
    g_pVB = new VertexBuffer(CURVE_STEPS * 2 * sizeof(BezierVertex), false, NULL);
    g_pVB->attributeCount = 3;
    g_pVB->stride = sizeof(BezierVertex);
    g_pVB->format = VERTEX_FLOAT4 | VERTEX_FLOAT3 << 4 | VERTEX_UBYTE4N << 8;
    BezierVertex* vertices = (BezierVertex*)g_pVB->Lock();
    for (int i = 0; i < CURVE_STEPS; i++) {
        float t = i / (CURVE_STEPS - 1.0f);
        float s = 1.0f - t;
        BezierVertex& first = vertices[i * 2];
        BezierVertex& second = vertices[i * 2 + 1];
        Vectormath::Aos::Vector4 bezier(s * s * s, 3.0f * s * s * t, 3.0f * t * t * s, t * t * t);
        int v = (int)(t * 255.0f);
        bezier.Store(first.bezier);
        first.hodograph = FVec3(3.0f * s * s, 6.0f * s * t, 3.0f * t * t);
        first.texcoord.x = 0;
        first.texcoord.y = v > 255 ? 255 : v;
        first.texcoord.z = 0;
        first.texcoord.w = 0;
        bezier.Store(second.bezier);
        second.hodograph = FVec3(3.0f * s * s, 6.0f * s * t, 3.0f * t * t);
        second.texcoord.x = 255;
        second.texcoord.y = v > 255 ? 255 : v;
        second.texcoord.z = 0;
        second.texcoord.w = 0;
    }
    g_pVB->Unlock();
}

BezierMesh::BezierMesh(int segments) {
    Init();
    dirty = true;
    fatness = 0.1f;
    rgba = FVec4(1.0f, 1.0f, 1.0f, 1.0f);
    perp = FVec3(0.0f, 0.0f, 1.0f);
    segmentCount = segments;
    points = new FVec3[segments * 3 + 1];
    coefficients = new Coefficients[segments];
    directions = new Directions[segments];
}

BezierMesh::~BezierMesh() {
    delete[] points;
    delete[] coefficients;
    delete[] directions;
}

int BezierMesh::GetPointCount() { return segmentCount * 3 + 1; }
void BezierMesh::SetRgba(const FVec4& value) { rgba = value; }
void BezierMesh::SetFatness(float value) { fatness = value; }
void BezierMesh::SetPerp(const FVec3& value) { perp = value; }

void BezierMesh::Set(int point, const FVec3& position) {
    dirty = true;
    points[point] = position;
}

/** Prepares the shader's numbers after a point has moved. */
void BezierMesh::ComputeCoefficients() {
    const FVec3* point = points;
    for (int i = 0; i < segmentCount; i++) {
        coefficients[i].x.x = point[0].x;
        coefficients[i].x.y = point[1].x;
        coefficients[i].x.z = point[2].x;
        coefficients[i].x.w = point[3].x;
        coefficients[i].y.x = point[0].y;
        coefficients[i].y.y = point[1].y;
        coefficients[i].y.z = point[2].y;
        coefficients[i].y.w = point[3].y;
        coefficients[i].z.x = point[0].z;
        coefficients[i].z.y = point[1].z;
        coefficients[i].z.z = point[2].z;
        coefficients[i].z.w = point[3].z;
        directions[i].x.x = point[1].x - point[0].x;
        directions[i].x.y = point[2].x - point[1].x;
        directions[i].x.z = point[3].x - point[2].x;
        directions[i].y.x = point[1].y - point[0].y;
        directions[i].y.y = point[2].y - point[1].y;
        directions[i].y.z = point[3].y - point[2].y;
        directions[i].z.x = point[1].z - point[0].z;
        directions[i].z.y = point[2].z - point[1].z;
        directions[i].z.z = point[3].z - point[2].z;
        point += 3;
    }
    dirty = false;
}

/** Moves the two neighbours of a point where segments meet, so that there is no corner in the curve. */
void BezierMesh::Smooth(int point) {
    FVec3 before = points[point - 1] - points[point];
    FVec3 after = points[point + 1] - points[point];
    FVec3 beforeStep = (before - after) * 0.5f;
    FVec3 afterStep = (after - before) * 0.5f;
    points[point - 1] = points[point] + beforeStep;
    points[point + 1] = points[point] + afterStep;
}

void BezierMesh::Render(Texture* texture) {
    if (dirty)
        ComputeCoefficients();
    glDisable(GL_CULL_FACE);
    Shaders::ProgramInfo* info = Shaders::GetProgram(Shaders::BEZIER_TEX_3D);
    ParamTable* parameters = info->paramTable;
    info->program->Enable();
    g_pVB->Enable(0, g_binding, 0);
    parameters->Set(ParamTable::kTex, texture);
    parameters->Set(ParamTable::kDisplacement, &fatness);
    parameters->Set(ParamTable::kOrientUp, &perp);
    parameters->Set(ParamTable::kDiffuse, &rgba);
    for (int i = 0; i < segmentCount; i++) {
        parameters->Set(ParamTable::kBezierX, &coefficients[i].x);
        parameters->Set(ParamTable::kBezierY, &coefficients[i].y);
        parameters->Set(ParamTable::kBezierZ, &coefficients[i].z);
        parameters->Set(ParamTable::kHodographX, &directions[i].x);
        parameters->Set(ParamTable::kHodographY, &directions[i].y);
        parameters->Set(ParamTable::kHodographZ, &directions[i].z);
        Shaders::SetProgramConstants(info);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, CURVE_STEPS * 2);
        GenericMesh::m_metricsIndexCount += CURVE_STEPS * 2;
        GenericMesh::m_metricsMeshCount++;
    }
    glEnable(GL_CULL_FACE);
}
