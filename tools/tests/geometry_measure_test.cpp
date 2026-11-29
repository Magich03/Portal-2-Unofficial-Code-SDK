#include "mathlib/mathlib.h"
#include "mathlib/planefit.h"
#include "mathlib/vplane.h"
#include <cstdio>
#include <cmath>
#include <cstring>

static unsigned state=181233;
static float Random(){state=state*1664525u+1013904223u;return float(state>>8)/8388608.0f-1;}
static Vector Point(){return Vector(Random()*16,Random()*16,Random()*16);}
static double Dot(const Vector &a,const Vector &b){return double(a.x)*b.x+double(a.y)*b.y+double(a.z)*b.z;}
static bool Near(double a,double b){return std::fabs(a-b)<=2e-5*(1+std::fabs(b));}
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    for(int test=0;test<10000;++test)
    {
        Vector p[4]={Point(),Point(),Point(),Point()};
        Vector a=p[1]-p[0],b=p[2]-p[0],c=p[3]-p[0];
        double cross[3]={double(a.y)*b.z-double(a.z)*b.y,double(a.z)*b.x-double(a.x)*b.z,double(a.x)*b.y-double(a.y)*b.x};
        double area=0.5*std::sqrt(cross[0]*cross[0]+cross[1]*cross[1]+cross[2]*cross[2]);
        double volume=std::fabs(cross[0]*c.x+cross[1]*c.y+cross[2]*c.z)/6;
        double volumeScale=(std::fabs(cross[0]*c.x)+std::fabs(cross[1]*c.y)+std::fabs(cross[2]*c.z))/6;
        float actualArea=TriangleArea(p[0],p[1],p[2]),actualVolume=TetrahedronVolume(p[0],p[1],p[2],p[3]);
        if(!Near(actualArea,area)||std::fabs(actualVolume-volume)>2e-6*(1+volumeScale)){std::printf("case %d area %.9g expected %.12g volume %.9g expected %.12g\n",test,actualArea,area,actualVolume,volume);return 2;}
        Vector normal=Point(),planePoint=Point(),first=p[0],second=p[1];
        float bias=Random();
        double da=Dot(normal,first-planePoint)+bias,db=Dot(normal,second-planePoint)+bias;
        ClipLineSegmentToPlane(normal,planePoint,&first,&second,bias);
        if(da<0&&db<0)
        {
            if(std::memcmp(&first,&vec3_invalid,sizeof(first))||std::memcmp(&second,&vec3_invalid,sizeof(second)))return 3;
        }
        else if(da>=0&&db>=0)
        {
            if(std::memcmp(&first,p,sizeof(first))||std::memcmp(&second,p+1,sizeof(second)))return 4;
        }
        else
        {
            const Vector &cut=da<0?first:second;
            double t=da/(da-db);
            for(int j=0;j<3;++j)if(!Near(cut[j],double(p[0][j])+(double(p[1][j])-p[0][j])*t))return 5;
        }
        Vector cloud[17];int count=test%18;
        for(int i=0;i<count;++i)cloud[i]=Point();
        VPlane plane(normal,bias);double expectedError=0;
        for(int i=0;i<count;++i){double d=Dot(normal,cloud[i])-bias;expectedError+=d*d;}
        float error=ComputeSquaredError(cloud,count,&plane);
        if(!Near(error,expectedError))return 6;
        if(out)
        {
            float result[]={actualArea,actualVolume,error};
            if(std::fwrite(result,sizeof(result),1,out)!=1||std::fwrite(&first,sizeof(first),1,out)!=1||std::fwrite(&second,sizeof(second),1,out)!=1)return 7;
        }
    }
    Vector zero(0,0,0),x(1,0,0),y(0,1,0),z(0,0,1);
    if(TriangleArea(zero,x,y)!=0.5f||TriangleArea(zero,x,x)!=0)return 8;
    if(!Near(TetrahedronVolume(zero,x,y,z),1.0/6)||TetrahedronVolume(zero,x,y,x)!=0)return 9;
    if(ComputeSquaredError(nullptr,0,nullptr)!=0||ComputeSquaredError(nullptr,-1,nullptr)!=0)return 10;
    Vector on(0,2,3),behind(-2,4,5);ClipLineSegmentToPlane(x,zero,&on,&behind,0);
    if(behind!=on)return 11;
    if(out&&std::fclose(out))return 12;
    std::puts("Geometry measures: 10000 double-oracle area/volume/clip/error cases and degenerate boundaries passed.");
    return 0;
}
