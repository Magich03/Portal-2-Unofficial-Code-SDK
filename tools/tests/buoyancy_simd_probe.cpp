#include "mathlib/ssemath.h"
#include "mathlib/box_buoyancy.h"
#include <cstdio>
extern fltx4 GetBoxBuoyancy3x4(const FourVectors &);
extern fltx4 GetBoxBuoyancy4x3(const fltx4 &,const fltx4 &,const fltx4 &,const fltx4 &);
int main()
{
    for(int scale=1;scale<=2;++scale)for(int h=-3;h<=3;++h)
    {
        Vector a(float(scale),0,0),b(0,float(scale),0),c(0,0,float(scale)),p(2,3,float(h));
        FourVectors packed;packed.LoadAndSwizzle(a,b,c,p);
        fltx4 result=GetBoxBuoyancy3x4(packed);
        Vector4D scalar=GetBoxBuoyancy(a,b,c,p);
        std::printf("s%d h%d SIMD %g %g %g %g scalar %g %g %g %g\n",scale,h,
            SubFloat(result,0),SubFloat(result,1),SubFloat(result,2),SubFloat(result,3),scalar.x,scalar.y,scalar.z,scalar.w);
    }
}
