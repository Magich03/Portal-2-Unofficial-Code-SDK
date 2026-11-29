#include "bitmap/imageformat.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <limits>

int main(int argc,char **argv)
{
    if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const float widths[]={1,2,4},depths[]={0,1,2,4};
    for(int round=0;round<2;++round)
    for(float w:widths)for(float h:widths)for(float d:depths)
    {
        KernelInfo_t k={};ImageLoader::ComputeNiceFilterKernel(w,h,d,&k);
        const int dims[]={k.m_nWidth,k.m_nHeight,k.m_nDepth,k.m_nDiameter};
        if(dims[0]!=(w>1?int(6*w):1) || dims[1]!=(h>1?int(6*h):1) || dims[2]!=(d>1?int(6*d):1) || dims[3]!=6)return 4;
        int n=dims[0]*dims[1]*dims[2];if(!k.m_pKernel || !k.m_pInvKernel || n>13824)return 5;
        float values[27648]={};float volume=(w>1?w:1)*(h>1?h:1)*(d>1?d:1);double sum=0,sumAbs=0;
        for(int i=0;i<n;++i)
        {
            if(!std::isfinite(k.m_pKernel[i]) || k.m_pInvKernel[i]!=k.m_pKernel[i]*volume)return 6;
            sum+=k.m_pKernel[i];sumAbs+=std::fabs(k.m_pKernel[i]);values[i]=k.m_pKernel[i];values[13824+i]=k.m_pInvKernel[i];
        }
        // Radial kernels contain negative weights; sequential float summation
        // loses precision for large volumes in the reference as well.
        const double accumulationBound=4.0*std::numeric_limits<float>::epsilon()*n*sumAbs;
        if(std::fabs(sum-1.0)>0.0001 && std::fabs(sum-1.0)>accumulationBound)return 7;
        if(std::fabs(sum-1.0)>0.0001)printf("Volume %g/%g/%g weight sum %.12g (bound %.9g)\n",w,h,d,sum,accumulationBound);
        if(fwrite(dims,sizeof(dims),1,out)!=1 || fwrite(values,sizeof(values),1,out)!=1)return 8;
        ImageLoader::CleanupNiceFilterKernel(&k);
#ifdef BITMAP_SOURCE_TEST
        if(k.m_pKernel || k.m_pInvKernel || k.m_nWidth)return 9;
        ImageLoader::CleanupNiceFilterKernel(&k);
#endif
    }
#ifdef BITMAP_SOURCE_TEST
    KernelInfo_t k={};ImageLoader::ComputeNiceFilterKernel(-1,1,0,&k);if(k.m_pKernel)return 10;
    ImageLoader::ComputeNiceFilterKernel(std::numeric_limits<float>::infinity(),1,0,&k);if(k.m_pKernel)return 11;
    ImageLoader::ComputeNiceFilterKernel(100000000,100000000,100000000,&k);if(k.m_pKernel)return 13;
    ImageLoader::ComputeNiceFilterKernel(1,1,0,nullptr);ImageLoader::CleanupNiceFilterKernel(nullptr);
#endif
    if(fclose(out))return 12;puts("72 smoothing kernels: dimensions, finite normalized weights, inverse weights and repeated lifecycle checks passed.");
}
