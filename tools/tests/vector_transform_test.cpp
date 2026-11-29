#include "mathlib/mathlib.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <windows.h>

static unsigned state=33518;
static float Random(){state=state*1664525u+1013904223u;return (float(state>>8)-8388608.0f)/8192;}
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    SYSTEM_INFO info;GetSystemInfo(&info);
    // Three floats directly before an inaccessible page expose any fourth-lane overread/write.
    char *memory=static_cast<char *>(VirtualAlloc(nullptr,info.dwPageSize*4,MEM_RESERVE,PAGE_NOACCESS));
    if(!memory||!VirtualAlloc(memory,info.dwPageSize,MEM_COMMIT,PAGE_READWRITE)||
       !VirtualAlloc(memory+info.dwPageSize*2,info.dwPageSize,MEM_COMMIT,PAGE_READWRITE))return 2;
    float *input=reinterpret_cast<float *>(memory+info.dwPageSize-12);
    float *output=reinterpret_cast<float *>(memory+info.dwPageSize*3-12);
    for(int test=0;test<10000;++test)
    {
        matrix3x4_t matrix;
        for(int row=0;row<3;++row)for(int col=0;col<4;++col)matrix[row][col]=Random();
        for(int i=0;i<3;++i)input[i]=Random();
        input[-1]=12345;output[-1]=67890;
        for(int mode=0;mode<2;++mode)
        {
            if(mode==0)VectorTransformSSE(input,matrix,output);
            else VectorRotateSSE(input,matrix,output);
            for(int row=0;row<3;++row)
            {
                double expected=mode==0?matrix[row][3]:0,scale=1+std::fabs(expected);
                for(int col=0;col<3;++col){double term=double(input[col])*matrix[row][col];expected+=term;scale+=std::fabs(term);}
                if(!std::isfinite(output[row])||std::fabs(output[row]-expected)>3e-7*scale)return 3;
            }
            if(input[-1]!=12345||output[-1]!=67890)return 4;
            if(out&&std::fwrite(output,12,1,out)!=1)return 5;
        }
    }
    matrix3x4_t identity(1,0,0,10,0,1,0,20,0,0,1,30);
    input[0]=1;input[1]=2;input[2]=3;
    VectorRotateSSE(input,identity,output);
    if(std::memcmp(input,output,12))return 6;
    VectorTransformSSE(input,identity,output);
    if(output[0]!=11||output[1]!=22||output[2]!=33)return 7;
    VirtualFree(memory,0,MEM_RELEASE);
    if(out&&std::fclose(out))return 8;
    std::puts("Vector transforms: 10000 affine/linear matrices, double-precision oracle, guarded three-float buffers and identity/translation checks passed.");
    return 0;
}
