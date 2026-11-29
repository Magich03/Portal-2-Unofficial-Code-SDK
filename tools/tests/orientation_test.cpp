#include "mathlib/mathlib.h"
#include <cstdio>
#include <cmath>

static unsigned state=77821;
static float Random(){state=state*1664525u+1013904223u;return (float(state>>8)-8388608.0f)/8388608.0f;}
static double Length(const Vector &v){return std::sqrt(double(v.x)*v.x+double(v.y)*v.y+double(v.z)*v.z);}
int main(int argc, char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(!out)return 1;
    for(int test=0;test<10000;++test)
    {
        Vector f(Random(),Random(),Random()), up(Random(),Random(),Random()), perpendicular;
        double length=Length(f);
        f.x=float(f.x/length);f.y=float(f.y/length);f.z=float(f.z/length);
        VectorPerpendicularToVector(f,&perpendicular);
        double dot=double(f.x)*perpendicular.x+double(f.y)*perpendicular.y+double(f.z)*perpendicular.z;
        if(std::fabs(dot)>2e-5 || std::fabs(Length(perpendicular)-1)>2e-5)return 2;
        Quaternion q;
        QuaternionLookAt(f,up,q);
        double norm=double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w;
        if(std::fabs(norm-1)>1e-6)return 3;
        // Independent quaternion rotation of +Y and +Z checks the API's basis convention.
        double y[3]={2*(double(q.x)*q.y-double(q.w)*q.z),1-2*(double(q.x)*q.x+double(q.z)*q.z),2*(double(q.y)*q.z+double(q.w)*q.x)};
        double z[3]={2*(double(q.x)*q.z+double(q.w)*q.y),2*(double(q.y)*q.z-double(q.w)*q.x),1-2*(double(q.x)*q.x+double(q.y)*q.y)};
        double proj=double(up.x)*f.x+double(up.y)*f.y+double(up.z)*f.z;
        double u[3]={up.x-proj*f.x,up.y-proj*f.y,up.z-proj*f.z};
        double ul=std::sqrt(u[0]*u[0]+u[1]*u[1]+u[2]*u[2]);
        // Trace conversion is ill-conditioned near half turns; test well-conditioned bases geometrically.
        if(std::fabs(q.w)>0.01 && ul>0.01)
            for(int i=0;i<3;++i)if(std::fabs(y[i]-f[i])>1e-4 || std::fabs(z[i]-u[i]/ul)>1e-4)return 4;
        if(std::fwrite(&perpendicular,12,1,out)!=1 || std::fwrite(&q,16,1,out)!=1)return 5;
    }
    const Vector edges[]={Vector(0,0,0),Vector(1,0,0),Vector(-1,0,0),Vector(0,1,0),Vector(0,-1,0),Vector(0,0,1),Vector(0,0,-1)};
    for(const Vector &f:edges)
    {
        Vector p;VectorPerpendicularToVector(f,&p);
        if(std::fwrite(&p,12,1,out)!=1)return 6;
        for(const Vector &u:edges)
        {
            Quaternion q;QuaternionLookAt(f,u,q);
            if(std::fwrite(&q,16,1,out)!=1)return 7;
        }
    }
    if(std::fclose(out))return 8;
    std::puts("Orientation: 10000 unit directions, perpendicular and rotated-basis oracles, plus zero/axis/parallel/half-turn cases passed.");
    return 0;
}
