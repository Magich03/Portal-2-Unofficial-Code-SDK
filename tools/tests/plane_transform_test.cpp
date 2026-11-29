#include "mathlib/vmatrix.h"
#include <cstdio>
#include <cstring>
#include <cmath>
static unsigned state=0x78921345;
static float Random() {state=1664525*state+1013904223;return (float(state>>8)/16777216.0f-.5f)*8;}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int test=0;test<5000;++test)
    {
        VMatrix matrix;
        for(int r=0;r<4;++r)for(int c=0;c<4;++c)matrix[r][c]=Random();
        cplane_t plane,result;
        memset(&plane,0x51,sizeof(plane));memset(&result,0x72,sizeof(result));
        plane.normal=Vector(Random(),Random(),Random());plane.dist=Random();
        if(test%5==0)matrix.Identity();
        if(test%5==1) {
            matrix.Identity();matrix[0][3]=4;matrix[1][3]=-2;matrix[2][3]=3;
            plane.normal=Vector(0,0,1);plane.dist=7;
        }
        MatrixTransformPlane(matrix,plane,result);
        if(test%5==1 && (result.normal!=Vector(0,0,1) || result.dist!=10))return 4;
        for(unsigned i=16;i<sizeof(result);++i)
            if(reinterpret_cast<unsigned char *>(&result)[i]!=0x72)return 5;
#ifdef TEST_SOURCE_BOUNDARIES
        // The archive's alias branch reads an uninitialized temporary. The
        // source must instead give the same result as the non-aliasing call.
        cplane_t alias=plane;
        MatrixTransformPlane(matrix,alias,alias);
        if(memcmp(&alias,&result,16)!=0)return 6;
        for(unsigned i=16;i<sizeof(alias);++i)
            if(reinterpret_cast<unsigned char *>(&alias)[i]!=0x51)return 7;
#endif
        float record[4]={result.normal.x,result.normal.y,result.normal.z,result.dist};
        for(float value:record)if(!std::isfinite(value))return 8;
        if(fwrite(record,sizeof(record),1,out)!=1)return 9;
    }
    if(fclose(out))return 10;
    puts("Plane transform: 5000 matrices, known translation and metadata-preservation checks passed.");
}
