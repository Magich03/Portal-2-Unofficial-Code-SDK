#include "mathlib/convex_bounds.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

static void check(bool ok) { if (!ok) { std::fprintf(stderr,"Bounds assertion failed\n"); std::exit(2); } }
static unsigned seed=98765;
static float value() { seed=1664525u*seed+1013904223u; return float(seed%10000)/100.0f; }
static fltx4 plane(const Vector &normal,float distance)
{ fltx4 result; SubFloat(result,0)=normal.x; SubFloat(result,1)=normal.y; SubFloat(result,2)=normal.z; SubFloat(result,3)=distance; return result; }
int main(int argc,char **argv)
{
    if(argc!=2) return 1;
    MathLib_Init();
    FILE *out=std::fopen(argv[1],"wb"); if(!out) return 1;
    for(int test=0;test<1000;++test)
    {
        Vector center(value()-50,value()-50,value()-50);
        Vector extent(value()+1,value()+1,value()+1);
        Vector axes[3];
        if(test<100) { axes[0].Init(1,0,0); axes[1].Init(0,1,0); axes[2].Init(0,0,1); }
        else { matrix3x4_t rotation; AngleMatrix(QAngle(value(),value(),value()),rotation);
            for(int a=0;a<3;++a) MatrixGetColumn(rotation,a,axes[a]); }
        fltx4 planes[8];
        for(int a=0;a<3;++a)
        {
            planes[2*a]=plane(axes[a],DotProduct(axes[a],center)-extent[a]);
            planes[2*a+1]=plane(-axes[a],DotProduct(-axes[a],center)-extent[a]);
        }
        planes[6]=planes[0]; planes[7]=planes[5];
        const int planeCount=test%2?8:6;
        Vector mins,maxs,onlyMin,onlyMax;
        check(FindConvexShapeLooseAABB(planes,planeCount,&mins,&maxs));
        check(FindConvexShapeLooseAABB(planes,planeCount,&onlyMin,nullptr));
        check(FindConvexShapeLooseAABB(planes,planeCount,nullptr,&onlyMax));
        check(mins==onlyMin && maxs==onlyMax);
        // Analytic AABB of the expanded oriented box, allowing the finite-quad
        // clipping arithmetic's cancellation at scale 100000.
        for(int a=0;a<3;++a)
        {
            double radius=0;
            for(int b=0;b<3;++b) radius+=std::fabs(double(axes[b][a]))*(extent[b]+100.0);
            check(std::fabs(mins[a]-(center[a]-radius))<0.15);
            check(std::fabs(maxs[a]-(center[a]+radius))<0.15);
        }
        check(std::fwrite(mins.Base(),sizeof(float),3,out)==3);
        check(std::fwrite(maxs.Base(),sizeof(float),3,out)==3);
    }
    for(int test=0;test<100;++test)
    {
        const int sides=3+test%10;
        float radius=value()+1, height=value()+1;
        fltx4 planes[14];
        for(int i=0;i<sides;++i)
        {
            double angle=6.283185307179586*i/sides;
            planes[i]=plane(Vector(float(-std::cos(angle)),float(-std::sin(angle)),0),-radius);
        }
        planes[sides]=plane(Vector(0,0,1),-height);
        planes[sides+1]=plane(Vector(0,0,-1),-height);
        Vector mins,maxs;
        check(FindConvexShapeLooseAABB(planes,sides+2,&mins,&maxs));
        double expectedMin[2]={1e9,1e9}, expectedMax[2]={-1e9,-1e9};
        for(int i=0;i<sides;++i)
        {
            double angle=6.283185307179586*(i+0.5)/sides;
            double r=(radius+100.0)/std::cos(3.141592653589793/sides);
            double point[]={r*std::cos(angle),r*std::sin(angle)};
            for(int a=0;a<2;++a)
            {
                if(point[a]<expectedMin[a]) expectedMin[a]=point[a];
                if(point[a]>expectedMax[a]) expectedMax[a]=point[a];
            }
        }
        for(int a=0;a<2;++a)
        {
            check(std::fabs(mins[a]-expectedMin[a])<0.15);
            check(std::fabs(maxs[a]-expectedMax[a])<0.15);
        }
        check(std::fabs(mins.z+height+100)<0.15 && std::fabs(maxs.z-height-100)<0.15);
        check(std::fwrite(mins.Base(),sizeof(float),3,out)==3);
        check(std::fwrite(maxs.Base(),sizeof(float),3,out)==3);
    }
    Vector unchanged(1,2,3);
    check(!FindConvexShapeLooseAABB(nullptr,0,&unchanged,nullptr));
    check(unchanged==Vector(1,2,3));
    fltx4 impossible[]={plane(Vector(1,0,0),1000),plane(Vector(-1,0,0),1000)};
    check(!FindConvexShapeLooseAABB(impossible,2,&unchanged,nullptr));
    check(unchanged==Vector(1,2,3));
    check(!FindConvexShapeLooseAABB(impossible,2,nullptr,nullptr));
    std::fclose(out); std::puts("1100 expanded boxes/prisms and failure contracts passed");
}
