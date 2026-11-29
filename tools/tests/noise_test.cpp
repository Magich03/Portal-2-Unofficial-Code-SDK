#include "mathlib/ssemath.h"
#include <cstdio>
#include <cmath>

FourVectors DNoiseSIMD(const fltx4 &,const fltx4 &,const fltx4 &);
static unsigned state=77238;
static float Random() { state=state*1664525u+1013904223u; return (float(state>>8)-8388608)/32768; }
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    const float edges[]={0,-0.0f,1,-1,255,256,-256,0.5f,1.0f/256,-1.0f/256,1.0f/512,-1.0f/512,32768,-32768};
    for(int i=0;i<10000;++i)
    {
        FourVectors pos;
        for(int lane=0;lane<4;++lane)
        {
            SubFloat(pos.x,lane)=i<14?edges[(i+lane)%14]:Random();
            SubFloat(pos.y,lane)=Random();SubFloat(pos.z,lane)=Random();
        }
        const FourVectors value=DNoiseSIMD(pos);
        const FourVectors curl=CurlNoiseSIMD(pos);
        const FourVectors overload=DNoiseSIMD(pos.x,pos.y,pos.z);
        for(int lane=0;lane<4;++lane)
        {
            FourVectors repeated;
            repeated.x=ReplicateX4(SubFloat(pos.x,lane));repeated.y=ReplicateX4(SubFloat(pos.y,lane));repeated.z=ReplicateX4(SubFloat(pos.z,lane));
            FourVectors scalar=DNoiseSIMD(repeated);
            FourVectors curlScalar=CurlNoiseSIMD(repeated);
            for(int axis=0;axis<3;++axis)
            {
                float actual=SubFloat(axis==0?value.x:axis==1?value.y:value.z,lane);
                float same=SubFloat(axis==0?overload.x:axis==1?overload.y:overload.z,lane);
                float single=SubFloat(axis==0?scalar.x:axis==1?scalar.y:scalar.z,0);
                float curlValue=SubFloat(axis==0?curl.x:axis==1?curl.y:curl.z,lane);
                float curlSingle=SubFloat(axis==0?curlScalar.x:axis==1?curlScalar.y:curlScalar.z,0);
                if(!std::isfinite(curlValue)||std::fabs(curlValue)>2.002f||curlValue!=curlSingle)return 5;
                if(!std::isfinite(actual)||std::fabs(actual)>1.001f||actual!=same||actual!=single)return 2;
            }
        }
        if(out&&std::fwrite(&value,sizeof(value),1,out)!=1)return 3;
        if(out&&std::fwrite(&curl,sizeof(curl),1,out)!=1)return 3;
    }
    if(out&&std::fclose(out))return 4;
    std::puts("Vector and curl noise: 10000 four-lane cases, range, lane isolation and overload checks passed.");
    return 0;
}
