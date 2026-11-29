#ifndef MATHLIB_BOX_BUOYANCY_H
#define MATHLIB_BOX_BUOYANCY_H
#include "mathlib/vector.h"
#include "mathlib/vector4d.h"
#include "mathlib/ssemath.h"

// Integrate the part below z=0. XYZ is the first volume moment (centroid times
// volume), W is volume. Box axes are right-handed half-edge vectors.
Vector4D GetBoxBuoyancy(const Vector &halfX, const Vector &halfY, const Vector &halfZ, const Vector &center);
// Signed face-pyramid contribution used to assemble the closed box integral.
Vector4D GetPyramidBuoyancy(const Vector &center, const Vector &halfU, const Vector &halfV, const Vector &faceOffset);
// SIMD results contain [X moment, Y moment, 0, volume]. FourVectors lanes hold
// halfX, halfY, halfZ, center, respectively. The 4x3 form ignores input W lanes.
fltx4 GetBoxBuoyancy3x4(const FourVectors &box);
fltx4 GetBoxBuoyancy4x3(const fltx4 &halfX,const fltx4 &halfY,const fltx4 &halfZ,const fltx4 &center);
#endif
