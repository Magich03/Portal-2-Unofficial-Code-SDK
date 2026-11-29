#ifndef PORTAL2_MATHLIB_PLANEFIT_H
#define PORTAL2_MATHLIB_PLANEFIT_H

class Vector;
class VPlane;

// Fit the selected coordinate as a linear function of the other two.
// Returns a normalized plane with a positive selected normal component.
// Fewer than three points or a degenerate fit returns false and clears the plane.
bool ComputeLeastSquaresPlaneFitX(const Vector *points, int count, VPlane *plane);
bool ComputeLeastSquaresPlaneFitY(const Vector *points, int count, VPlane *plane);
bool ComputeLeastSquaresPlaneFitZ(const Vector *points, int count, VPlane *plane);

// Sum of squared plane-equation residuals; geometric squared distances if normal is unit length.
float ComputeSquaredError(const Vector *points, int count, const VPlane *plane);

// The library supplies the three axis specializations (0=X, 1=Y, 2=Z).
template<int Axis>
bool ComputeLeastSquaresPlaneFit(const Vector *points, int count, VPlane *plane);

#endif
