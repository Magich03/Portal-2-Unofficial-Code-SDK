#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <climits>
#include <vector>

static ImageLoader::ResampleInfo_t Info(unsigned short *src, unsigned short *dst, int sw,int sh,int dw,int dh,int flag)
{
    ImageLoader::ResampleInfo_t i;
    i.m_pSrc=reinterpret_cast<unsigned char *>(src);i.m_pDest=reinterpret_cast<unsigned char *>(dst);
    i.m_nSrcWidth=sw;i.m_nSrcHeight=sh;i.m_nDestWidth=dw;i.m_nDestHeight=dh;
    i.m_nSrcDepth=3;i.m_nDestDepth=2;i.m_flSrcGamma=2.2f;i.m_flDestGamma=0.5f;i.m_nFlags=flag;
    for(int c=0;c<4;++c){i.m_flColorScale[c]=0.3f;i.m_flColorGoal[c]=0.7f;}
    return i;
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const int widths[]={1,2,3,7,8,16},heights[]={1,2,5,8},dests[]={1,2,3},flags[]={0,1,2,4,63};
    for(int sw:widths)for(int sh:heights)for(int dw:dests)for(int dh:dests)
    {
        if(dw>sw || dh>sh)continue;
        for(int flag:flags)for(int alias=0;alias<2;++alias)for(int pattern=0;pattern<3;++pattern)
        {
            unsigned short src[2056],saved[2056],dst[2056];
            for(int n=0;n<2056;++n){src[n]=pattern==0?0:pattern==1?65535:static_cast<unsigned short>(n*7919+n/13);dst[n]=0xABCD;}
            memcpy(saved,src,sizeof(src));auto *target=alias?src:dst;
            auto info=Info(src+4,target+4,sw,sh,dw,dh,flag);
            if(!ImageLoader::ResampleRGBA16161616(info))return 4;
            if(!alias && memcmp(src,saved,sizeof(src)))return 5;
            for(int n=0;n<2056;++n)if((n<4 || n>=4+dw*dh*4) && target[n]!=(alias?saved[n]:0xABCD))return 6;
            if(pattern<2)for(int n=4;n<4+dw*dh*4;++n)if(target[n]!=(pattern==0?0:65535))return 7;
            if(fwrite(target,sizeof(dst),1,out)!=1)return 8;
        }
    }
    // Cross the signed and unsigned accumulator boundaries with large boxes.
    const int counts[]={32768,32769,65536,65538,131072};
    for(int count:counts)
    {
        std::vector<unsigned short> src(count*4);
        for(int n=0;n<count;++n){src[n*4]=65535;src[n*4+1]=32768;src[n*4+2]=1;src[n*4+3]=0;}
        unsigned short dst[12];for(auto &v:dst)v=0xABCD;
        auto info=Info(src.data(),dst+4,count,1,1,1,0);
        if(!ImageLoader::ResampleRGBA16161616(info))return 9;
        for(int n=0;n<4;++n)if(dst[n]!=0xABCD || dst[n+8]!=0xABCD)return 10;
        if(dst[6]!=1 || dst[7]!=0)return 11;
        if(fwrite(dst,sizeof(dst),1,out)!=1)return 12;
    }
#ifdef BITMAP_SOURCE_TEST
    unsigned short src[16]={},dst[16],before[16];for(auto &v:dst)v=0xABCD;memcpy(before,dst,sizeof(dst));
    auto info=Info(src,dst,2,2,0,1,0);if(ImageLoader::ResampleRGBA16161616(info))return 13;
    info.m_nDestWidth=4;if(ImageLoader::ResampleRGBA16161616(info))return 14;
    info.m_nDestWidth=1;info.m_nSrcWidth=INT_MAX;if(ImageLoader::ResampleRGBA16161616(info))return 15;
    info.m_nSrcWidth=2;info.m_pSrc=nullptr;if(ImageLoader::ResampleRGBA16161616(info))return 16;
    if(memcmp(before,dst,sizeof(dst)))return 17;
#endif
    if(fclose(out))return 18;
    puts("4050 16-bit resampling cases plus five accumulator-boundary boxes passed.");
}
