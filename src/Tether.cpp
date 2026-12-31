#include "Tether.h"

Tether::~Tether() { delete mesh; }
void Tether::SetRgba(const FVec4& value) { rgba = value; }
const FVec4& Tether::GetRgba() const { return rgba; }
void Tether::SetStartPos(const FVec3& position) { start = position; }

void Tether::SetStartPos(const FVec3& position, const FVec3& direction) {
    start = position;
    startDirection = direction;
}

void Tether::SetHoldPos(const FVec3& position, const FVec3& direction) {
    hold = position;
    holdDirection = direction;
}

void Tether::SetEndPos(const FVec3& position) { end = position; }
const FVec3& Tether::GetEndPos() const { return end; }
