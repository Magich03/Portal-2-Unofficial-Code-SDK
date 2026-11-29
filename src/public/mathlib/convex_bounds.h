#pragma once
#include "mathlib/ssemath.h"

// Each plane is (inward normal XYZ, distance W), with inside n*x >= distance.
// Normals must be unit length. The planes are expanded by 100 units and clipped
// from finite 100000-unit face quads: this is a loose bound, not an exact AABB
// or a test of whether the original half-space intersection is bounded/empty.
// Either output may be null. On failure outputs are unchanged.
bool FindConvexShapeLooseAABB(const fltx4 *planes, int count, Vector *mins, Vector *maxs);
