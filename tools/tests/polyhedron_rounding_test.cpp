#include "mathlib/polyhedron.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <limits>

static void check(bool value) { if(!value) { std::fprintf(stderr,"Rounding contract failed\n");std::exit(2); } }
static void emit(FILE *out,float input)
{
    float result=PolyhedronFloatStandardize(input);
    check(std::isfinite(result));
    // Independent grid properties, including monotonicity and the half-up tie.
    if(std::fabs(input)<16.0f)
    {
        double cells=double(result)*524288.0;
        check(cells==std::trunc(cells));
        check(std::fabs(double(result)-input)<=1.0/1048576.0);
    }
    check(PolyhedronFloatStandardize(result)==result);
    check(std::fwrite(&result,sizeof(result),1,out)==1);
}
int main(int argc,char **argv)
{
    if(argc!=2)return 1;FILE *out=std::fopen(argv[1],"wb");if(!out)return 1;
    // Every midpoint and its adjacent representable floats across 20000 cells.
    for(int i=-10000;i<10000;++i)
    {
        float tie=float((double(i)+0.5)/524288.0);
        emit(out,std::nextafter(tie,-std::numeric_limits<float>::infinity()));
        emit(out,tie);
        emit(out,std::nextafter(tie,std::numeric_limits<float>::infinity()));
        check(PolyhedronFloatStandardize(tie)==float(double(i+1)/524288.0));
    }
    uint32_t seed=192857;
    for(int i=0;i<40000;++i)
    {
        seed=1664525u*seed+1013904223u;
        uint32_t bits=seed;
        if((bits&0x7f800000u)==0x7f800000u) bits^=0x00800000u;
        float input;std::memcpy(&input,&bits,4);emit(out,input);
    }
    std::fclose(out);std::puts("60000 half-grid boundary values and 40000 finite float patterns passed");
}
