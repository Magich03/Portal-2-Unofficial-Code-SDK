#include "mathlib/polygon.h"
#include "mathlib/mathlib.h"
#include <cstdio>
#include <cmath>
static unsigned state=92318;
static float Random(){state=state*1664525u+1013904223u;return (float(state>>8)-8388608.0f)/8388608.0f;}
static double Turn(const Vector &a,const Vector &b,const Vector &c,const Vector &n)
{
    double x=a.x-double(b.x),y=a.y-double(b.y),z=a.z-double(b.z);
    double u=c.x-double(b.x),v=c.y-double(b.y),w=c.z-double(b.z);
    return (y*w-z*v)*n.x+(z*u-x*w)*n.y+(x*v-y*u)*n.z;
}
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(!out)return 1;
    MathLib_Init();
    for(int test=0;test<10000;++test)
    {
        int count=3+test%8;
        float angle=Random()*3, tilt=Random()*3;
        Vector u(std::cos(angle),std::sin(angle),0);
        Vector v(-std::sin(angle)*std::cos(tilt),std::cos(angle)*std::cos(tilt),std::sin(tilt));
        Vector normal(-u.y*v.z,u.x*v.z,-std::cos(tilt));
        Vector origin(Random()*10,Random()*10,Random()*10), vertices[10], dented[10];
        float radius=2+std::fabs(Random())*10;
        for(int i=0;i<count;++i)
        {
            float a=float(i*6.283185307179586/count);
            vertices[i]=origin+u*(radius*std::cos(a))+v*(radius*std::sin(a));
            dented[i]=vertices[i];
        }
        if(test%2 && count>=5)dented[1]=origin;
        int index=test%count;
        bool triplet=IsConcave(dented[(index+count-1)%count],dented[index],dented[(index+1)%count],normal);
        bool indexed=IsConcave(dented,count,index,normal),all=IsConcave(dented,count,normal);
        if(triplet!=indexed)return 2;
        double turn=Turn(dented[(index+count-1)%count],dented[index],dented[(index+1)%count],normal);
        if(std::fabs(turn)>1e-4 && triplet!=(turn<0))return 3;
        bool expectedAll=false;
        for(int i=0;i<count;++i)expectedAll|=Turn(dented[(i+count-1)%count],dented[i],dented[(i+1)%count],normal)<-1e-4;
        if(all!=expectedAll)return 4;
        float px=Random()*radius*2,py=Random()*radius*2,height=Random()*20;
        Vector point=origin+u*px+v*py+normal*height;
        float distance=12345;
        bool inside=IsPointInPolygonPrism(vertices,count,point,0,&distance);
        bool noDistance=IsPointInPolygonPrism(vertices,count,point,0,nullptr);
        if(inside!=noDistance)return 5;
        // Independent regular-polygon half-plane test in its original 2D frame.
        bool expectedInside=true,nearEdge=false;
        for(int i=0;i<count;++i)
        {
            double a=i*6.283185307179586/count,b=((i+1)%count)*6.283185307179586/count;
            double x=radius*std::cos(a),y=radius*std::sin(a);
            double edge=(radius*std::cos(b)-x)*(py-y)-(radius*std::sin(b)-y)*(px-x);
            expectedInside&=edge>=0;nearEdge|=std::fabs(edge)<0.001;
        }
        if(!nearEdge && expectedInside!=inside)return 6;
        if(inside && std::fabs(distance-height)>0.001)return 7;
        if(!inside && distance!=12345)return 8;
        float result[]={float(triplet),float(indexed),float(all),float(inside),distance,float(noDistance)};
        if(std::fwrite(result,sizeof(result),1,out)!=1)return 9;
    }
    Vector square[]={Vector(0,0,0),Vector(1,0,0),Vector(1,1,0),Vector(0,1,0)};
    float distance=99;
    if(!IsPointInPolygonPrism(square,4,Vector(0,0,5),0,&distance) || std::fabs(distance+5)>1e-5)return 10;
    if(!IsPointInPolygonPrism(square,4,Vector(-0.125f,0.5f,0),0.125f))return 11;
    if(IsPointInPolygonPrism(square,4,Vector(-0.25f,0.5f,0),0.125f))return 12;
    if(std::fclose(out))return 13;
    std::puts("Polygon: 10000 rotated/translated convex and dented polygons, double turn and independent 2D prism oracles, distances and tolerance edges passed.");
    return 0;
}
