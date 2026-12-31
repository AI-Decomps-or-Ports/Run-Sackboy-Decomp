#include "Tether.h"

BezierMesh::~BezierMesh() {
    delete[] points;
    delete[] buffer2c;
    delete[] buffer30;
}

int BezierMesh::GetPointCount() { return segmentCount * 3 + 1; }
void BezierMesh::SetRgba(const FVec4& value) { rgba = value; }
void BezierMesh::SetFatness(float value) { fatness = value; }
void BezierMesh::SetPerp(const FVec3& value) { perp = value; }

void BezierMesh::Set(int point, const FVec3& position) {
    dirty = true;
    points[point] = position;
}
