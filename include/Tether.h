#pragma once
#include "types.h"

/** The colour of the string, light blue. A copy in every file that includes this. */
#define STRING_COLOUR_VALUES 100 / 255.0f, 187 / 255.0f, 254 / 255.0f, 1.0f
static const FVec4 STRING_COLOUR(STRING_COLOUR_VALUES);

class Texture;
class VertexBuffer;

/** A curved strip through control points. */
class BezierMesh {
public:
    /** The four control points of a segment, one component after another, as the shader wants them. */
    struct Coefficients { FVec4 x, y, z; };
    /** The steps between those control points. */
    struct Directions { FVec3 x, y, z; };

    bool dirty;          /* 0x0: a point has moved */
    float fatness;       /* 0x4 */
    FVec3 perp;          /* 0x8 */
    FVec4 rgba;          /* 0x14 */
    int segmentCount;    /* 0x24 */
    FVec3* points;       /* 0x28: segmentCount * 3 + 1 of them */
    Coefficients* coefficients;  /* 0x2c: for each segment */
    Directions* directions;      /* 0x30 */

    static bool g_bInitialised;
    static u32 g_binding;
    static VertexBuffer* g_pVB;

    static void Init();
    BezierMesh(int segments);
    ~BezierMesh();
    int GetPointCount();
    void SetRgba(const FVec4& value);
    void SetFatness(float value);
    void SetPerp(const FVec3& value);
    void Set(int point, const FVec3& position);
    void ComputeCoefficients();
    void Smooth(int point);
    void Render(Texture* texture);
};

/** The string between Sackboy and the menu: a chain of points that pull on each other. */
class Tether {
public:
    /** HOLD_POINT is held by something in the middle of the string. */
    enum { POINT_COUNT = 16, HOLD_POINT = 6 };

    bool isLoose;        /* 0x0: only the start is fixed */
    float gravity;       /* 0x4 */
    float stiffness;     /* 0x8 */
    float restLength;    /* 0xc: of the piece between two points */
    float damping;       /* 0x10 */
    FVec4 rgba;          /* 0x14 */
    FVec3 points[POINT_COUNT];       /* 0x24 */
    FVec3 velocities[POINT_COUNT];   /* 0xe4 */
    FVec3 startDirection;  /* 0x1a4 */
    FVec3 holdDirection;   /* 0x1b0 */
    BezierMesh* mesh;    /* 0x1bc */

    Tether(bool loose);
    ~Tether();
    void SetPhysics(float newGravity, float newStiffness, float newRestLength, float newDamping) {
        gravity = newGravity;
        stiffness = newStiffness;
        restLength = newRestLength;
        damping = newDamping;
    }
    void SetRgba(const FVec4& value);
    const FVec4& GetRgba() const;
    void SetStartPos(const FVec3& position);
    void SetStartPos(const FVec3& position, const FVec3& direction);
    void SetHoldPos(const FVec3& position, const FVec3& direction);
    void SetEndPos(const FVec3& position);
    const FVec3& GetEndPos() const;
    void Stabilise(int steps);
    void Update(float time);
    void Render(Texture* texture);
};
