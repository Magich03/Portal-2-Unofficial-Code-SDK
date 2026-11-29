#include "mathlib/mathlib.h"
#include "mathlib/planefit.h"
#include "mathlib/vplane.h"
#include <cmath>

float TriangleArea(const Vector &p0,const Vector &p1,const Vector &p2)
{
    const Vector cross=CrossProduct(p1-p0,p2-p0);
    return 0.5f*std::sqrt((cross.z*cross.z+cross.y*cross.y)+cross.x*cross.x);
}

float TetrahedronVolume(const Vector &p0,const Vector &p1,const Vector &p2,const Vector &p3)
{
    const Vector edge=p1-p0, cross=CrossProduct(p2-p0,p3-p0);
    const float volume=((edge.z*cross.z+edge.y*cross.y)+edge.x*cross.x)*(1.0f/6.0f);
    return volume<0 ? -volume : volume;
}

void ClipLineSegmentToPlane(const Vector &normal,const Vector &planePoint,
                           Vector *p1,Vector *p2,float bias)
{
    const Vector a=*p1-planePoint,b=*p2-planePoint;
    const float da=(normal.x*a.x+normal.y*a.y)+normal.z*a.z+bias;
    const float db=(normal.z*b.z+normal.x*b.x)+normal.y*b.y+bias;
    if(da>=0)
    {
        if(db>=0)return;
        const Vector delta=(*p2-*p1)*da;
        *p2=*p1+delta*(1.0f/(da-db));
    }
    else if(db>=0)
    {
        const Vector delta=(*p1-*p2)*db;
        *p1=*p2+delta*(1.0f/(db-da));
    }
    else
    {
        *p1=vec3_invalid;
        *p2=vec3_invalid;
    }
}

float ComputeSquaredError(const Vector *points,int count,const VPlane *plane)
{
    float error=0;
    for(int i=0;i<count;++i)
    {
        const Vector &p=points[i], &n=plane->m_Normal;
        // Preserve the reference's unrolled dot-product rounding order.
        const bool xzy=(i%4==1)||(i>=count-count%4);
        const float dot=xzy ? (p.x*n.x+p.z*n.z)+p.y*n.y : (p.x*n.x+p.y*n.y)+p.z*n.z;
        const float distance=dot-plane->m_Dist;
        error+=distance*distance;
    }
    return error;
}
