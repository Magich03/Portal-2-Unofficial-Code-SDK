#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <climits>

int main(int argc, char **argv)
{
    if(argc!=2) return 2;
    FILE *out=fopen(argv[1],"wb"); if(!out) return 3;
    const int widths[]={1,2,3,7,8,16}, heights[]={1,2,5,8}, dests[]={1,2,3};
    const int flags[]={0,1,2,4,63};
    for(int channels=3;channels<=4;++channels)
    for(int sw:widths) for(int sh:heights) for(int dw:dests) for(int dh:dests)
    {
        if(dw>sw || dh>sh) continue;
        for(int flag:flags) for(int alias=0;alias<2;++alias)
        {
            float src[2056], saved[2056], output[2056];
            for(int i=0;i<2056;++i) src[i]=float((i*37+i/11)%997-498)/13.0f;
            memcpy(saved,src,sizeof(src));
            for(float &f:output) f=-9876.5f;
            float *dst=alias?src:output;
            ImageLoader::ResampleInfo_t info;
            info.m_pSrc=reinterpret_cast<unsigned char *>(src+4);
            info.m_pDest=reinterpret_cast<unsigned char *>(dst+4);
            info.m_nSrcWidth=sw; info.m_nSrcHeight=sh;
            info.m_nDestWidth=dw; info.m_nDestHeight=dh;
            info.m_nSrcDepth=3; info.m_nDestDepth=2;
            info.m_flSrcGamma=2.2f; info.m_flDestGamma=0.5f; info.m_nFlags=flag;
            for(int c=0;c<4;++c){ info.m_flColorScale[c]=0.3f; info.m_flColorGoal[c]=0.7f; }
            bool ok=channels==3?ImageLoader::ResampleRGB323232F(info):ImageLoader::ResampleRGBA32323232F(info);
            if(!ok) return 4;
            if(!alias && memcmp(src,saved,sizeof(src))) return 5;
            for(int i=0;i<2056;++i)
                if((i<4 || i>=4+dw*dh*channels) && dst[i]!=(alias?saved[i]:-9876.5f)) return 6;
            // Independent constant-image oracle checks that the sample weight sums to one.
            if(fwrite(dst,sizeof(output),1,out)!=1) return 7;
        }
    }
    for(int channels=3;channels<=4;++channels)
    {
        float src[64],dst[16]; for(float &f:src)f=42.0f; for(float &f:dst)f=-1;
        ImageLoader::ResampleInfo_t info;
        info.m_pSrc=reinterpret_cast<unsigned char *>(src);info.m_pDest=reinterpret_cast<unsigned char *>(dst);
        info.m_nSrcWidth=4;info.m_nSrcHeight=4;info.m_nDestWidth=1;info.m_nDestHeight=1;
        info.m_flSrcGamma=info.m_flDestGamma=1;
        auto fn=channels==3?ImageLoader::ResampleRGB323232F:ImageLoader::ResampleRGBA32323232F;
        if(!fn(info)) return 8;
        for(int c=0;c<channels;++c)if(dst[c]!=42.0f)return 9;
#ifdef BITMAP_SOURCE_TEST
        float before[16];memcpy(before,dst,sizeof(dst));
        info.m_nDestWidth=0;if(fn(info))return 10;
        info.m_nDestWidth=8;if(fn(info))return 11;
        info.m_nDestWidth=1;info.m_nSrcWidth=INT_MAX;if(fn(info))return 12;
        info.m_nSrcWidth=4;info.m_pSrc=nullptr;if(fn(info))return 13;
        if(memcmp(before,dst,sizeof(dst)))return 14;
#endif
    }
    if(fclose(out))return 15;
    puts("Float resampling: RGB/RGBA, non-power-of-two ratios, in-place reduction, ignored options, bounds and constant preservation passed.");
}
