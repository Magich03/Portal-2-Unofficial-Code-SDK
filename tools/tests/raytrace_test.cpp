#include "raytrace.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
static void check(bool ok) { if(!ok){std::fprintf(stderr,"Ray trace assertion failed\n");std::exit(2);} }
static unsigned seed=73624;
static float sample() {seed=seed*1664525u+1013904223u;return float(seed%60000)/1000-30;}
int main(int argc,char **argv)
{
    if(argc!=2)return 1;MathLib_Init();FILE *out=std::fopen(argv[1],"wb");if(!out)return 1;
    RayTracingEnvironment scene;
    for(int x=0;x<4;++x)for(int y=0;y<4;++y)
    {
        float a=-20+10.0f*x,b=-20+10.0f*y;
        scene.AddQuad(100+2*(x*4+y),Vector(a,b,0),Vector(a+10,b,0),Vector(a+10,b+10,0),Vector(a,b+10,0),Vector(1,1,1));
    }
    scene.SetupAccelerationStructure();
    for(int mode=0;mode<3;++mode)for(int test=0;test<1000;++test)
    {
        FourRays rays;
        bool expected[4];
        for(int lane=0;lane<4;++lane)
        {
            float x=sample()+0.0003f,y=sample()+0.0007f;
            bool upward=(test+lane)%2!=0;
            rays.origin.X(lane)=x;rays.origin.Y(lane)=y;rays.origin.Z(lane)=upward?-10:10;
            rays.direction.X(lane)=0;rays.direction.Y(lane)=0;rays.direction.Z(lane)=upward?1:-1;
            expected[lane]=std::fabs(x)<20 && std::fabs(y)<20 && (mode==0 || (mode==1?upward:!upward));
        }
        RayTracingResult result;
        scene.Trace4Rays(rays,Four_Zeros,ReplicateX4(100),&result,-1,nullptr,RTECullMode_t(mode));
        for(int lane=0;lane<4;++lane)
        {
            check((result.HitIds[lane]>=0)==expected[lane]);
            if(expected[lane])
            {
                check(std::fabs(SubFloat(result.HitDistance,lane)-10)<0.001);
                check(std::fabs(result.surface_normal.Z(lane)-1)<0.001);
            }
            float record[]={float(result.HitIds[lane]),SubFloat(result.HitDistance,lane),result.surface_normal.X(lane),result.surface_normal.Y(lane),result.surface_normal.Z(lane)};
            check(std::fwrite(record,sizeof(record),1,out)==1);
        }
    }
    std::fclose(out);std::puts("12000 ray results: independent hits/misses and three cull modes passed");
}
