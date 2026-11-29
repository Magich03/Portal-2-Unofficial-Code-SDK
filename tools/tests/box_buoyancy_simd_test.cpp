#include "mathlib/box_buoyancy.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <initializer_list>
static unsigned state=82319;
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
        float roll=Random()*3;if(test<1000)roll=0;
        Vector yu(-std::sin(a),std::cos(a),0),zu(std::cos(a)*std::sin(b),std::sin(a)*std::sin(b),std::cos(b));
        Vector y=(yu*std::cos(roll)+zu*std::sin(roll))*hy;
        Vector z=(zu*std::cos(roll)-yu*std::sin(roll))*hz;
        Vector center(Random()*5,Random()*5,Random()*8);
        FourVectors packed;packed.LoadAndSwizzle(x,y,z,center);
        fltx4 a4=Four_Zeros,b4=Four_Zeros,c4=Four_Zeros,p4=Four_Zeros;
        for(int i=0;i<3;++i){SubFloat(a4,i)=x[i];SubFloat(b4,i)=y[i];SubFloat(c4,i)=z[i];SubFloat(p4,i)=center[i];}
        SubFloat(a4,3)=17;SubFloat(b4,3)=-12;SubFloat(c4,3)=42;SubFloat(p4,3)=91;
        fltx4 result=GetBoxBuoyancy3x4(packed),other=GetBoxBuoyancy4x3(a4,b4,c4,p4);
        if(std::memcmp(&result,&other,16))return 2;
        if(SubFloat(result,2)!=0)return 3;
        Vector4D scalar=GetBoxBuoyancy(x,y,z,center);
        double scale=1+8.0*hx*hy*hz*(1+std::fabs(center.x)+std::fabs(center.y));
        for(int i: {0,1,3})
            if(!std::isfinite(SubFloat(result,i))||std::fabs(SubFloat(result,i)-scalar[i])>0.0001*scale)return 4;
        if(std::fwrite(&result,16,1,out)!=1)return 5;
    }
    for(int h=-2;h<=2;++h)
    {
        FourVectors box;box.LoadAndSwizzle(Vector(1,0,0),Vector(0,1,0),Vector(0,0,1),Vector(2,3,float(h)));
        fltx4 r=GetBoxBuoyancy3x4(box);
        float volume=h>=1?0:(h<=-1?8:4);
        float expected[]={2*volume,3*volume,0,volume};
        for(int i=0;i<4;++i)if(std::fabs(SubFloat(r,i)-expected[i])>1e-5)return 6;
    }
    if(std::fclose(out))return 7;
    std::puts("SIMD buoyancy: 10000 boxes, both packed layouts identical, W inputs ignored, Z output zero, scalar volume/moment comparison passed.");
    return 0;
}
