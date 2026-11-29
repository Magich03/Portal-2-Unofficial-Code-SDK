#include "mathlib/mathlib.h"
#include <cmath>

static inline float LineDot(const Vector &a,const Vector &b)
{
    return (a.z*b.z + a.y*b.y) + a.x*b.x;
}

bool CalcLineToLineIntersectionSegment(const Vector &p1,const Vector &p2,
    const Vector &p3,const Vector &p4,Vector *s1,Vector *s2,float *t1,float *t2)
{
    const float epsilon=0.000001f;
    Vector p13=p1-p3,p43=p4-p3;
    if(std::fabs(p43.x)<epsilon && std::fabs(p43.y)<epsilon && std::fabs(p43.z)<epsilon)
        return false;
    Vector p21=p2-p1;
    if(std::fabs(p21.x)<epsilon && std::fabs(p21.y)<epsilon && std::fabs(p21.z)<epsilon)
        return false;
    float d1343=LineDot(p13,p43),d4321=LineDot(p43,p21);
    float d4343=LineDot(p43,p43),d2121=LineDot(p21,p21);
    float denominator=d2121*d4343-d4321*d4321;
    if(std::fabs(denominator)<epsilon) return false;
    float d1321=LineDot(p13,p21);
    *t1=(d1343*d4321-d1321*d4343)/denominator;
    *t2=(d1343+d4321*(*t1))/d4343;

    // Portal 2 callers may request only the parameters. Point outputs are a
    // pair: the reference writes neither point if either pointer is null.
    if(s1 && s2)
    {
        s1->x=p1.x+*t1*p21.x;
        s1->y=p1.y+*t1*p21.y;
        s1->z=p1.z+*t1*p21.z;
        s2->x=p3.x+*t2*p43.x;
        s2->y=p3.y+*t2*p43.y;
        s2->z=p3.z+*t2*p43.z;
    }
    return true;
}
