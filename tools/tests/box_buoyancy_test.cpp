#include "mathlib/box_buoyancy.h"
#include <cstdio>
#include <cmath>
static unsigned state=65218;
static float Random(){state=state*1664525u+1013904223u;return (float(state>>8)-8388608.0f)/8388608.0f;}
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;if(!out)return 1;
    for(int test=0;test<10000;++test)
    {
        float a=Random()*3,b=Random()*3;
        float hx=0.5f+std::fabs(Random())*4,hy=0.5f+std::fabs(Random())*4,hz=0.5f+std::fabs(Random())*4;
        if(test<1000)a=b=0;
        Vector x(std::cos(a)*std::cos(b)*hx,std::sin(a)*std::cos(b)*hx,-std::sin(b)*hx);
        Vector y(-std::sin(a)*hy,std::cos(a)*hy,0);
        Vector z(std::cos(a)*std::sin(b)*hz,std::sin(a)*std::sin(b)*hz,std::cos(b)*hz);
        Vector center(Random()*5,Random()*5,Random()*8);
        Vector4D result=GetBoxBuoyancy(x,y,z,center);
        double full=8.0*hx*hy*hz;
        if(!std::isfinite(result.w)||result.w < -1e-4*full || result.w>full*(1+1e-4))return 2;
        double top=center.z+std::fabs(x.z)+std::fabs(y.z)+std::fabs(z.z);
        double bottom=center.z-std::fabs(x.z)-std::fabs(y.z)-std::fabs(z.z);
        if(test<1000 || top<=0 || bottom>=0)
        {
            double volume=full,centroidZ=center.z;
            if(bottom>=0)volume=0;
            else if(top>0){double height=hz-center.z;volume=4.0*hx*hy*height;centroidZ=(center.z-hz)/2;}
            double expected[]={center.x*volume,center.y*volume,centroidZ*volume,volume};
            for(int j=0;j<4;++j)
                if(std::fabs(result[j]-expected[j])>1e-4*(1+full+std::fabs(expected[j])))return 3;
        }
        Vector4D face=GetPyramidBuoyancy(center,x,y,z);
        if(std::fwrite(&result,16,1,out)!=1 || std::fwrite(&face,16,1,out)!=1)return 4;
    }
    for(int height=-2;height<=2;++height)
    {
        Vector4D r=GetBoxBuoyancy(Vector(1,0,0),Vector(0,1,0),Vector(0,0,1),Vector(1,2,float(height)));
        double volume=height>=1?0:(height<=-1?8:4);
        double cz=height<=-1?height:-0.5;
        double expected[]={volume,2*volume,cz*volume,volume};
        for(int i=0;i<4;++i)if(std::fabs(r[i]-expected[i])>1e-5)return 5;
    }
    if(std::fclose(out))return 6;
    std::puts("Buoyancy: 10000 oriented boxes; volume bounds, axis-aligned analytic cuts, fully submerged/dry integrals passed.");
    return 0;
}
