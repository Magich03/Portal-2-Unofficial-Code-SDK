#include "mathlib/planefit.h"
#include "mathlib/vplane.h"
#include <cstdio>
#include <cmath>
#include <cstring>

static unsigned state=89211;
static float Random()
{
    state=state*1664525u+1013904223u;
    return float(state>>8)/8388608.0f-1.0f;
}
typedef bool (*Fit)(const Vector *,int,VPlane *);
static Fit functions[]={ComputeLeastSquaresPlaneFitX,ComputeLeastSquaresPlaneFitY,ComputeLeastSquaresPlaneFitZ};
static Fit templates[]={ComputeLeastSquaresPlaneFit<0>,ComputeLeastSquaresPlaneFit<1>,ComputeLeastSquaresPlaneFit<2>};

int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    for(int test=0;test<10000;++test)for(int axis=0;axis<3;++axis)
    {
        const int xAxis=axis==0?2:0, yAxis=axis==1?2:1, count=8+test%25;
        Vector points[32];
        const float a=Random()*2,b=Random()*2,c=Random()*10;
        for(int i=0;i<count;++i)
        {
            points[i][xAxis]=Random()*16;
            points[i][yAxis]=Random()*16;
            points[i][axis]=a*points[i][xAxis]+b*points[i][yAxis]+c+(test%2?Random()*0.2f:0);
        }
        VPlane plane,other;
        if(!functions[axis](points,count,&plane)||!templates[axis](points,count,&other))return 2;
        if(std::memcmp(&plane,&other,sizeof(plane)))return 3;
        if(std::fabs(plane.m_Normal.Length()-1)>1e-6||plane.m_Normal[axis]<=0)return 4;
        // Independent double-precision centered regression; no raw second-moment subtraction.
        double mx=0,my=0,mz=0;
        for(int i=0;i<count;++i){mx+=points[i][xAxis];my+=points[i][yAxis];mz+=points[i][axis];}
        mx/=count;my/=count;mz/=count;
        double xx=0,yy=0,xy=0,xz=0,yz=0;
        for(int i=0;i<count;++i)
        {
            double x=points[i][xAxis]-mx,y=points[i][yAxis]-my,z=points[i][axis]-mz;
            xx+=x*x;yy+=y*y;xy+=x*y;xz+=x*z;yz+=y*z;
        }
        double det=xx*yy-xy*xy;
        double expectedA=(xz*yy-xy*yz)/det, expectedB=(xx*yz-xy*xz)/det;
        double actualA=-plane.m_Normal[xAxis]/plane.m_Normal[axis];
        double actualB=-plane.m_Normal[yAxis]/plane.m_Normal[axis];
        if(std::fabs(expectedA-actualA)>2e-5||std::fabs(expectedB-actualB)>2e-5)return 5;
        if(std::fabs(plane.m_Dist/plane.m_Normal[axis]-(mz-expectedA*mx-expectedB*my))>5e-5)return 6;
        if(out&&std::fwrite(&plane,sizeof(plane),1,out)!=1)return 7;
    }
    Vector line[3]={Vector(0,0,0),Vector(1,1,1),Vector(2,2,2)};
    for(int axis=0;axis<3;++axis)for(int count=-1;count<=3;++count)
    {
        VPlane plane(Vector(1,2,3),4);
        if(functions[axis](count<=0?nullptr:line,count,&plane))return 8;
        if(plane.m_Normal.x!=0||plane.m_Normal.y!=0||plane.m_Normal.z!=0||plane.m_Dist!=0)return 9;
    }
    // Right-triangle area varies across the reference determinant cutoff (s^4).
    const float scales[]={0.01f,0.031f,0.032f,0.1f,1.0f};
    for(int axis=0;axis<3;++axis)for(float scale:scales)
    {
        Vector p[3]={Vector(0,0,0),Vector(0,0,0),Vector(0,0,0)};
        int xAxis=axis==0?2:0,yAxis=axis==1?2:1;
        p[1][xAxis]=scale;p[2][yAxis]=scale;
        VPlane plane;bool result=functions[axis](p,3,&plane);
        if(out)
        {
            float flag=result?1.0f:0.0f;
            if(std::fwrite(&flag,sizeof(flag),1,out)!=1||std::fwrite(&plane,sizeof(plane),1,out)!=1)return 7;
        }
    }
    if(out&&std::fclose(out))return 10;
    std::puts("Plane fit: 30000 noisy/exact fits, double centered-regression oracle, axis templates, degenerate input and determinant boundaries passed.");
    return 0;
}
