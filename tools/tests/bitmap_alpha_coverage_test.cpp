#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#ifdef BITMAP_SOURCE_TEST
#include "../../src/bitmap/image_resample_internal.h"
#else
namespace ImageLoader {
template<int Mode,int Nice> class CKernelWrapper {
public:
    static void AddAlphaToAlphaResult(const KernelInfo_t &,const ResampleInfo_t &,int,int,int,float,float *);
    static void AdjustAlphaChannel(const KernelInfo_t &,const ResampleInfo_t &,int,int,int,float *);
};
}
#endif
void Add(const KernelInfo_t &k,const ImageLoader::ResampleInfo_t &i,int pos,int nice,float alpha,float *coverage)
{
#ifdef BITMAP_SOURCE_TEST
    ImageLoader::detail::AddAlpha(k,i,pos,pos+1,pos-1,nice!=0,alpha,coverage);
#else
    if(nice)ImageLoader::CKernelWrapper<2,1>::AddAlphaToAlphaResult(k,i,pos,pos+1,pos-1,alpha,coverage);
    else ImageLoader::CKernelWrapper<2,0>::AddAlphaToAlphaResult(k,i,pos,pos+1,pos-1,alpha,coverage);
#endif
}
void Adjust(const KernelInfo_t &k,const ImageLoader::ResampleInfo_t &i,int nice,int wr,int hr,int dr,float *coverage)
{
#ifdef BITMAP_SOURCE_TEST
    ImageLoader::detail::AdjustAlpha(k,i,wr,hr,dr,coverage);
#else
    if(nice)ImageLoader::CKernelWrapper<2,1>::AdjustAlphaChannel(k,i,wr,hr,dr,coverage);
    else ImageLoader::CKernelWrapper<2,0>::AdjustAlphaChannel(k,i,wr,hr,dr,coverage);
#endif
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const float thresholds[]={-1,0,0.4f,1};const float alphas[]={0,127.5f,255};const int positions[]={-5,0,9};
    for(int shape=0;shape<2;++shape)for(int nice=0;nice<2;++nice)for(int flags=0;flags<8;++flags)
    for(float threshold:thresholds)for(float alpha:alphas)for(int pos:positions)
    {
        unsigned char src[512],saved[512],dst[80],original[80];float coverage[136],weights[18];
        for(int n=0;n<512;++n)src[n]=static_cast<unsigned char>(n*71+n/11);
        memcpy(saved,src,sizeof(src));for(int n=0;n<80;++n)dst[n]=static_cast<unsigned char>(n%3==0?255:n*17);
        memcpy(original,dst,sizeof(dst));for(int n=0;n<136;++n)coverage[n]=-9876;
        for(int n=0;n<18;++n)weights[n]=n%4==0?1:n%4==1?-0.25f:n%4==2?0:0.0625f;
        ImageLoader::ResampleInfo_t i;i.m_pSrc=src;i.m_pDest=dst+8;i.m_nFlags=flags<<3;
        i.m_nSrcWidth=shape?8:4;i.m_nSrcHeight=4;i.m_nSrcDepth=shape?4:1;
        i.m_nDestWidth=2;i.m_nDestHeight=2;i.m_nDestDepth=shape?2:1;i.m_flAlphaHiFreqThreshhold=threshold;
        int count=i.m_nSrcWidth*i.m_nSrcHeight*i.m_nSrcDepth;for(int n=0;n<count;++n)coverage[4+n]=float(n%11);
        KernelInfo_t k={weights,weights,nice?3:2,2,shape?2:1,nice?6:1};
        Add(k,i,pos,nice,alpha,coverage+4);Add(k,i,pos+1,nice,255-alpha,coverage+4);
        // The reference calls adjustment once per destination depth slice.
        for(int repeat=0;repeat<i.m_nDestDepth;++repeat)Adjust(k,i,nice,shape?4:2,2,shape?2:0,coverage+4);
        if(memcmp(src,saved,sizeof(src)))return 4;
        for(int n=0;n<136;++n)if((n<4 || n>=4+count) && coverage[n]!=-9876)return 5;
        int bytes=i.m_nDestWidth*i.m_nDestHeight*i.m_nDestDepth*4;
        for(int n=0;n<80;++n)if((n<8 || n>=8+bytes || (n-8)%4!=3) && dst[n]!=original[n])return 6;
        if(fwrite(coverage,sizeof(coverage),1,out)!=1 || fwrite(dst,sizeof(dst),1,out)!=1)return 7;
    }
    if(fclose(out))return 8;puts("1152 alpha-coverage cases: thresholds, repeated volume adjustment, inverse weights, wrap/clamp, bounds and RGB preservation.");
}
