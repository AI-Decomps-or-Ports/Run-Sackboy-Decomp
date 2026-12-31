#include "Tether.h"

#include <GLES2/gl2.h>
#include <math.h>

static const FVec4 STRING_COLOUR(100 / 255.0f, 187 / 255.0f, 254 / 255.0f, 1.0f);

Tether::Tether(bool loose) {
    for (int i = 0; i < POINT_COUNT; i++) {
        points[i] = FVec3(i * 0.25f, 0.0f, 0.0f);
        velocities[i] = FVec3(0.0f, 0.0f, 0.0f);
    }
    rgba = STRING_COLOUR;
    isLoose = loose;
    stiffness = 0.3f;
    restLength = 0.1f;
    gravity = -0.00001f;
    damping = 0.98f;
    mesh = new BezierMesh(5);
    mesh->SetFatness(0.025f);
}

Tether::~Tether() { delete mesh; }
void Tether::SetRgba(const FVec4& value) { rgba = value; }
const FVec4& Tether::GetRgba() const { return rgba; }
void Tether::SetStartPos(const FVec3& position) { points[0] = position; }

void Tether::SetStartPos(const FVec3& position, const FVec3& direction) {
    points[0] = position;
    startDirection = direction;
}

void Tether::SetHoldPos(const FVec3& position, const FVec3& direction) {
    points[HOLD_POINT] = position;
    holdDirection = direction;
}

void Tether::SetEndPos(const FVec3& position) { points[POINT_COUNT - 1] = position; }
const FVec3& Tether::GetEndPos() const { return points[POINT_COUNT - 1]; }

/** Lays the points in a straight line and lets the string come to rest.
 *  ORIGINAL BEHAVIOR: a step is a sixteenth of the way although there are fifteen pieces. */
void Tether::Stabilise(int steps) {
    FVec3 step = (points[POINT_COUNT - 1] - points[0]) * (1.0f / 16.0f);
    for (int i = 1; i < POINT_COUNT - 1; i++) {
        points[i] = points[0] + step * i;
        velocities[i] = FVec3(0.0f, 0.0f, 0.0f);
    }
    for (int i = 0; i < steps; i++)
        Update(1.0f / 60.0f);
}

static inline float Length(const FVec3& vector) {
    return sqrtf(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
}

void Tether::Update(float time) {
    static float lengths[POINT_COUNT];
    static FVec3 directions[POINT_COUNT];

    if (!isLoose) {
        points[POINT_COUNT - 2] = points[POINT_COUNT - 1];
        points[POINT_COUNT - 2].x -= 0.1f;
    }
    for (int step = 0; step < 2; step++) {
        if (isLoose) {
            for (int i = 1; i < POINT_COUNT; i++) {
                points[i] += velocities[i];
                points[i].x -= time;
            }
        } else {
            for (int i = 1; i < POINT_COUNT - 2; i++) {
                if (i != HOLD_POINT) {
                    points[i] += velocities[i];
                    points[i].x -= time;
                }
            }
        }
        for (int i = 0; i < POINT_COUNT - 1; i++) {
            directions[i] = points[i + 1] - points[i];
            lengths[i] = Length(directions[i]);
            directions[i] /= lengths[i];
        }
        for (int i = 1; i < POINT_COUNT - 1; i++) {
            velocities[i] *= damping;
            float before = (lengths[i - 1] - restLength) * stiffness;
            float after = (lengths[i] - restLength) * stiffness;
            velocities[i] -= directions[i - 1] * before;
            velocities[i] += directions[i] * after;
            velocities[i].y += gravity;
        }
        if (!isLoose) {
            FVec3 startTarget = points[0] + startDirection;
            FVec3 beforeTarget = points[HOLD_POINT] + holdDirection;
            FVec3 afterTarget = points[HOLD_POINT] - holdDirection;
            FVec3 fromStart = startTarget - points[1];
            float startLength = Length(fromStart);
            fromStart /= startLength;
            FVec3 beforeHold = beforeTarget - points[HOLD_POINT - 1];
            float beforeLength = Length(beforeHold);
            beforeHold /= beforeLength;
            FVec3 afterHold = afterTarget - points[HOLD_POINT + 1];
            float afterLength = Length(afterHold);
            afterHold /= afterLength;
            float fromStartForce = (startLength - 0.05f) * stiffness;
            float beforeHoldForce = (beforeLength - 0.05f) * stiffness;
            float afterHoldForce = (afterLength - 0.05f) * stiffness;
            velocities[1] += fromStart * fromStartForce;
            velocities[HOLD_POINT - 1] += beforeHold * beforeHoldForce;
            velocities[HOLD_POINT + 1] += afterHold * afterHoldForce;
        }
    }
    if (isLoose) {
        for (int i = 0; i < POINT_COUNT - 1; i++) {
            FVec3 difference = points[i + 1] - points[i];
            float length = Length(difference);
            if (length > restLength)
                points[i + 1] = points[i] + difference * (restLength / length);
        }
    }
    for (int i = 0; i < POINT_COUNT; i++)
        mesh->Set(i, points[i]);
    for (int i = 3; i < POINT_COUNT - 1; i += 3)
        mesh->Smooth(i);
}

void Tether::Render(Texture* texture) {
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    mesh->SetRgba(rgba);
    mesh->Render(texture);
    glDepthMask(GL_TRUE);
}
