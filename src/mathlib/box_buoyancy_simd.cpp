#include "mathlib/box_buoyancy.h"

namespace
{
Vector Lane(const FourVectors &v,int lane)
{
    return Vector(SubFloat(v.x,lane),SubFloat(v.y,lane),SubFloat(v.z,lane));
}

// Integrate up to four clipped face triangles together. Inactive lanes contain
// zero vertices, so their determinant and moment contributions are zero.
fltx4 FaceIntegral(const Vector &center,const Vector &u,const Vector &v,const Vector &offset)
{
    Vector face=center+offset;
    Vector corners[]={face+u+v,face+u-v,face-u-v,face-u+v}, clipped[8];
    int count=0;Vector previous=corners[3];
    for(const Vector &current:corners)
    {
        if(previous.z*current.z<0)
        {
            float t=previous.z/(previous.z-current.z),s=1-t;
            clipped[count++]=Vector(current.x*t+previous.x*s,current.y*t+previous.y*s,0);
        }
        if(current.z<=0)clipped[count++]=current;
        previous=current;
    }
    if(count<3)return Four_Zeros;
    FourVectors a,b,c;
    a.x=a.y=a.z=b.x=b.y=b.z=c.x=c.y=c.z=Four_Zeros;
    for(int i=2;i<count;++i)
    {
        int lane=i-2;
        SubFloat(a.x,lane)=clipped[0].x;SubFloat(a.y,lane)=clipped[0].y;SubFloat(a.z,lane)=clipped[0].z;
        SubFloat(b.x,lane)=clipped[i-1].x;SubFloat(b.y,lane)=clipped[i-1].y;SubFloat(b.z,lane)=clipped[i-1].z;
        SubFloat(c.x,lane)=clipped[i].x;SubFloat(c.y,lane)=clipped[i].y;SubFloat(c.z,lane)=clipped[i].z;
    }
    fltx4 cx=SubSIMD(MulSIMD(a.z,b.y),MulSIMD(a.y,b.z));
    fltx4 cy=SubSIMD(MulSIMD(a.x,b.z),MulSIMD(a.z,b.x));
    fltx4 cz=SubSIMD(MulSIMD(a.y,b.x),MulSIMD(a.x,b.y));
    fltx4 volume=AbsSIMD(MulSIMD(AddSIMD(AddSIMD(MulSIMD(c.z,cz),MulSIMD(c.y,cy)),MulSIMD(c.x,cx)),ReplicateX4(1.0f/6.0f)));
    fltx4 mx=MulSIMD(MulSIMD(AddSIMD(AddSIMD(a.x,b.x),c.x),ReplicateX4(0.25f)),volume);
    fltx4 my=MulSIMD(MulSIMD(AddSIMD(AddSIMD(a.y,b.y),c.y),ReplicateX4(0.25f)),volume);
    Vector normal(u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x);
    float sign=((face.z*normal.z+face.y*normal.y)+face.x*normal.x)<0?-1.0f:1.0f;
    fltx4 result=Four_Zeros;
    for(int i=0;i<4;++i)
    {
        SubFloat(result,0)+=SubFloat(mx,i);
        SubFloat(result,1)+=SubFloat(my,i);
        SubFloat(result,3)+=SubFloat(volume,i);
    }
    result=MulSIMD(result,ReplicateX4(sign));
    SubFloat(result,2)=0;
    return result;
}
}

fltx4 GetBoxBuoyancy3x4(const FourVectors &box)
{
    Vector x=Lane(box,0),y=Lane(box,1),z=Lane(box,2),center=Lane(box,3);
    fltx4 result=AddSIMD(FaceIntegral(center,y,x,-z),FaceIntegral(center,x,y,z));
    result=AddSIMD(result,FaceIntegral(center,z,x,y));
    result=AddSIMD(result,FaceIntegral(center,x,z,-y));
    result=AddSIMD(result,FaceIntegral(center,y,z,x));
    return AddSIMD(result,FaceIntegral(center,z,y,-x));
}

fltx4 GetBoxBuoyancy4x3(const fltx4 &x,const fltx4 &y,const fltx4 &z,const fltx4 &center)
{
    FourVectors packed;
    packed.LoadAndSwizzle(x,y,z,center);
    return GetBoxBuoyancy3x4(packed);
}
