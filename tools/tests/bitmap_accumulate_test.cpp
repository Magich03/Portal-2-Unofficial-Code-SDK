#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#ifdef BITMAP_SOURCE_TEST
#include "../../src/bitmap/image_resample_internal.h"
#else
// Test-only declarations of exported reference template instantiations.
namespace ImageLoader {
template<int Mode,int Nice> class CKernelWrapper {
public:
    static void ComputeAveragedColor(const KernelInfo_t &, const ResampleInfo_t &, int,int,int,float *,float *);
};
}
#endif
void Average(const KernelInfo_t &k,const ImageLoader::ResampleInfo_t &i,int x,int y,int z,int mode,int nice,float *gamma,float *out)
{
#ifdef BITMAP_SOURCE_TEST
    ImageLoader::detail::AverageColor(k,i,x,y,z,static_cast<ImageLoader::detail::SampleMode>(mode),nice!=0,gamma,out);
#else
    using Fn=void (*)(const KernelInfo_t &,const ImageLoader::ResampleInfo_t &,int,int,int,float *,float *);
    const Fn functions[]={ImageLoader::CKernelWrapper<0,0>::ComputeAveragedColor,ImageLoader::CKernelWrapper<0,1>::ComputeAveragedColor,
        ImageLoader::CKernelWrapper<1,0>::ComputeAveragedColor,ImageLoader::CKernelWrapper<1,1>::ComputeAveragedColor,
        ImageLoader::CKernelWrapper<2,0>::ComputeAveragedColor,ImageLoader::CKernelWrapper<2,1>::ComputeAveragedColor};
    functions[mode*2+nice](k,i,x,y,z,gamma,out);
#endif
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const int shapes[][3]={{4,8,1},{8,4,4}},kernels[][3]={{1,1,1},{2,2,2},{3,2,3}};
    const int positions[]={-5,0,9};const unsigned char alphas[]={0,127,191,192,193,254,255};
    for(int mode=0;mode<3;++mode)for(int nice=0;nice<2;++nice)for(int flags=0;flags<8;++flags)
    for(int pos:positions)for(const auto &shape:shapes)for(const auto &ks:kernels)for(int g=0;g<2;++g)
    {
        unsigned char source[512],saved[512];
        for(int n=0;n<128;++n){for(int c=0;c<3;++c)source[n*4+c]=static_cast<unsigned char>(n*37+c*71+n/11);source[n*4+3]=alphas[n%7];}
        memcpy(saved,source,sizeof(source));float gamma[256];for(int n=0;n<256;++n)gamma[n]=g?float(n*n)/255.0f:float(n);
        float weights[18];for(int n=0;n<18;++n)weights[n]=(n%4==0)?0.125f:(n%4==1)?-0.25f:(n%4==2)?0:0.0625f;
        KernelInfo_t k={weights,nullptr,ks[0],ks[1],ks[2],nice?6:1};
        ImageLoader::ResampleInfo_t i;i.m_pSrc=source;i.m_nSrcWidth=shape[0];i.m_nSrcHeight=shape[1];i.m_nSrcDepth=shape[2];i.m_nFlags=flags<<3;
        float result[6]={-9876,1,2,3,4,-9876};
        Average(k,i,pos,pos+1,pos-1,mode,nice,gamma,result+1);
        if(result[0]!=-9876 || result[5]!=-9876 || memcmp(source,saved,sizeof(source)))return 4;
        if(fwrite(result,sizeof(result),1,out)!=1)return 5;
    }
    if(fclose(out))return 6;
    puts("1728 RGBA accumulation cases: color/normal/alpha-test modes, wrap/clamp, negative and zero weights, alpha boundaries and guards.");
}
