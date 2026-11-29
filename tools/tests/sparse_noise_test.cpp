#include "mathlib/noise.h"
#include <cstdio>
#include <cmath>

static unsigned state=8271;
static float Random(){state=state*1664525u+1013904223u;return float(state>>8)/16777216.0f;}
static float Linear(float x){return x;}
static float Quadratic(float x){return x*x;}
static float Smooth(float x){return x*x*x*(x*(x*6-15)+10);}
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    float (*shapes[])(float)={Linear,Quadratic,Smooth};
    for(int test=0;test<10000;++test)
    {
        // Reference indexing is undefined near the X wrap seam; compare its defined interior.
        Vector p(2+Random()*250,2+Random()*250,2+Random()*250);
        for(auto shape:shapes)
        {
            float value=TileableSparseConvolutionNoise(p,shape);
            float plain=SparseConvolutionNoise(p,shape);
            if(!std::isfinite(value)||value<0||value>1||value!=plain)return 2;
            if(out&&std::fwrite(&value,sizeof(value),1,out)!=1)return 3;
        }
    }
#ifdef TEST_SOURCE_BOUNDARIES
    // Dyadic coordinates keep periodic translations exactly representable.
    const float edges[]={-256.0f,-0.125f,0.0f,0.125f,255.875f,256.0f};
    for(float edge:edges)for(int axis=0;axis<3;++axis)for(auto shape:shapes)
    {
        Vector p(0.375f,12.5f,-0.625f);p[axis]=edge;
        float base=TileableSparseConvolutionNoise(p,shape);
        if(!std::isfinite(base)||base<0||base>1)return 4;
        for(int shift=-2;shift<=2;++shift)
        {
            Vector shifted=p;shifted[axis]+=shift*256.0f;
            if(base!=TileableSparseConvolutionNoise(shifted,shape))return 5;
        }
        Vector before=p,after=p;before[axis]-=1.0f/4096;after[axis]+=1.0f/4096;
        if(std::fabs(TileableSparseConvolutionNoise(before,shape)-TileableSparseConvolutionNoise(after,shape))>0.002f)return 6;
    }
#endif
    if(out&&std::fclose(out))return 7;
    std::puts("Sparse noise: 10000 interior points, three callbacks, range and exported-name equivalence passed.");
#ifdef TEST_SOURCE_BOUNDARIES
    std::puts("Source boundaries: periodic translations and seam continuity passed on all axes.");
#endif
    return 0;
}
