#include "mathlib/box_buoyancy.h"
#include <cmath>

Vector4D GetPyramidBuoyancy(const Vector &center,const Vector &u,const Vector &v,const Vector &offset)
{
    Vector face=center+offset;
    Vector corners[4]={face+u+v,face+u-v,face-u-v,face-u+v};
    Vector clipped[8]; int count=0;
    Vector previous=corners[3];
    for(int i=0;i<4;++i)
    {
        const Vector &current=corners[i];
        if(previous.z*current.z<0)
        {
            float t=previous.z/(previous.z-current.z),s=1.0f-t;
            clipped[count++]=Vector(current.x*t+previous.x*s,current.y*t+previous.y*s,0);
        }
        if(current.z<=0)clipped[count++]=current;
        previous=current;
    }
    Vector normal(u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x);
    float sign=((face.z*normal.z+face.y*normal.y)+face.x*normal.x)<0 ? -1.0f : 1.0f;
    Vector4D result(0,0,0,0);
    for(int i=2;i<count;++i)
    {
        const Vector &a=clipped[0], &b=clipped[i-1], &c=clipped[i];
        Vector cross(a.z*b.y-a.y*b.z,a.x*b.z-a.z*b.x,a.y*b.x-a.x*b.y);
        float volume=std::fabs(((c.z*cross.z+c.y*cross.y)+c.x*cross.x)*(1.0f/6.0f));
        result.w+=volume;
        result.x+=((a.x+b.x)+c.x)*0.25f*volume;
        result.y+=((a.y+b.y)+c.y)*0.25f*volume;
        result.z+=((a.z+b.z)+c.z)*0.25f*volume;
    }
    result.x*=sign;result.y*=sign;result.z*=sign;result.w*=sign;
    return result;
}

Vector4D GetBoxBuoyancy(const Vector &x,const Vector &y,const Vector &z,const Vector &center)
{
    Vector4D faces[]={GetPyramidBuoyancy(center,y,x,-z),GetPyramidBuoyancy(center,x,y,z),
        GetPyramidBuoyancy(center,z,x,y),GetPyramidBuoyancy(center,x,z,-y),
        GetPyramidBuoyancy(center,y,z,x),GetPyramidBuoyancy(center,z,y,-x)};
    Vector4D result=faces[0];
    for(int i=1;i<6;++i)
    {result.x+=faces[i].x;result.y+=faces[i].y;result.z+=faces[i].z;result.w+=faces[i].w;}
    return result;
}
