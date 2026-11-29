#include "mathlib/planefit.h"
#include "mathlib/vplane.h"
#include "mathlib/mathlib.h"
#include <cmath>

template<int Axis>
bool ComputeLeastSquaresPlaneFit(const Vector *points, int count, VPlane *plane)
{
    static_assert(Axis >= 0 && Axis < 3, "Plane-fit axis must be X, Y or Z");
    plane->m_Normal.Init(0,0,0);
    plane->m_Dist = 0;
    if (count < 3) return false;

    // Swap the dependent coordinate with Z before forming the normal equations.
    const int xAxis = Axis == 0 ? 2 : 0;
    const int yAxis = Axis == 1 ? 2 : 1;
    float sx=0, sy=0, sz=0, xx=0, yy=0, xy=0, xz=0, yz=0;
    for (int i=0; i<count; ++i)
    {
        const float x=points[i][xAxis], y=points[i][yAxis], z=points[i][Axis];
        sx+=x; sy+=y; sz+=z;
        xx+=x*x; yy+=y*y; xy+=x*y; xz+=x*z; yz+=y*z;
    }
    const float n=float(count), inverseCount=1.0f/n;
    const float mx=sx*inverseCount, my=sy*inverseCount, mz=sz*inverseCount;
    xx-=(mx*mx)*n; yy-=(my*my)*n; xy-=(mx*my)*n;
    xz-=(mx*mz)*n; yz-=(my*mz)*n;
    const float determinant=xx*yy-xy*xy;
    if (!(std::fabs(determinant)>1.0e-6f)) return false;

    const float inverseDeterminant=1.0f/determinant;
    const float a=(xz*yy-xy*yz)*inverseDeterminant;
    const float b=(xx*yz-xy*xz)*inverseDeterminant;
    // Reference computes the intercept with extended intermediate precision.
    const float intercept=float((double(mz)-double(a)*mx)-double(b)*my);
    Vector normal(-a,-b,1.0f);
    const float length=VectorNormalize(normal);
    plane->m_Dist=intercept/length;
    plane->m_Normal[xAxis]=normal.x;
    plane->m_Normal[yAxis]=normal.y;
    plane->m_Normal[Axis]=normal.z;
    return true;
}

template bool ComputeLeastSquaresPlaneFit<0>(const Vector *,int,VPlane *);
template bool ComputeLeastSquaresPlaneFit<1>(const Vector *,int,VPlane *);
template bool ComputeLeastSquaresPlaneFit<2>(const Vector *,int,VPlane *);

bool ComputeLeastSquaresPlaneFitX(const Vector *points,int count,VPlane *plane)
{ return ComputeLeastSquaresPlaneFit<0>(points,count,plane); }
bool ComputeLeastSquaresPlaneFitY(const Vector *points,int count,VPlane *plane)
{ return ComputeLeastSquaresPlaneFit<1>(points,count,plane); }
bool ComputeLeastSquaresPlaneFitZ(const Vector *points,int count,VPlane *plane)
{ return ComputeLeastSquaresPlaneFit<2>(points,count,plane); }
