#include "mathlib/mathlib.h"
#include "mathlib/vplane.h"
#include <cmath>
#include <cfloat>

namespace
{
void SidePlanes(const Vector &origin,const Vector &forward,const Vector &axis,
                float tangent,VPlane &positive,VPlane &negative)
{
    Vector a=axis+forward*tangent;
    Vector b=a-axis*2.0f;
    const float invA=1.0f/(std::sqrt((a.z*a.z+a.y*a.y)+a.x*a.x)+FLT_EPSILON);
    const float invB=1.0f/(std::sqrt((b.z*b.z+b.y*b.y)+b.x*b.x)+FLT_EPSILON);
    a*=invA; b*=invB;
    positive.Init(a,DotProduct(a,origin));
    negative.Init(b,DotProduct(b,origin));
}
}

void GeneratePerspectiveFrustum(const Vector &origin,const Vector &forward,
    const Vector &right,const Vector &up,float nearZ,float farZ,
    float fovX,float fovY,VPlane *planes)
{
    const float depth=DotProduct(origin,forward);
    planes[FRUSTUM_NEARZ].Init(forward,nearZ+depth);
    planes[FRUSTUM_FARZ].Init(-forward,-farZ-depth);
    const float radiansX=(fovX*0.5f)*(float(M_PI)/180.0f);
    const float radiansY=(fovY*0.5f)*(float(M_PI)/180.0f);
    SidePlanes(origin,forward,right,float(std::tan(double(radiansX))),
               planes[FRUSTUM_LEFT],planes[FRUSTUM_RIGHT]);
    SidePlanes(origin,forward,up,float(std::tan(double(radiansY))),
               planes[FRUSTUM_BOTTOM],planes[FRUSTUM_TOP]);
}

void GenerateOrthoFrustum(const Vector &origin,const Vector &forward,
    const Vector &right,const Vector &up,float left,float rightEdge,
    float bottom,float top,float nearZ,float farZ,VPlane *planes)
{
    const float depth=DotProduct(origin,forward);
    const float horizontal=DotProduct(origin,right);
    const float vertical=(origin.z*up.z+origin.y*up.y)+origin.x*up.x;
    planes[FRUSTUM_NEARZ].Init(forward,nearZ+depth);
    planes[FRUSTUM_FARZ].Init(-forward,-farZ-depth);
    planes[FRUSTUM_LEFT].Init(right,left+horizontal);
    planes[FRUSTUM_RIGHT].Init(-right,-rightEdge-horizontal);
    planes[FRUSTUM_BOTTOM].Init(up,bottom+vertical);
    planes[FRUSTUM_TOP].Init(-up,-top-vertical);
}
