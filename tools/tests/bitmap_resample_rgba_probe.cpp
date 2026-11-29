// Reference characterization fixture for the pending source RGBA8888 resampler.
#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>

int main(int argc,char **argv)
{
    if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const int shapes[][3]={{8,8,1},{4,8,2},{8,4,4},{3,5,1}};
    const float gamma[][2]={{1,1},{2.2f,2.2f},{2.2f,1}};
    int count=0;
    for(int shape=0;shape<4;++shape)for(int mode=0;mode<3;++mode)
    for(int flags=0;flags<64;++flags)for(int g=0;g<3;++g)
    for(int color=0;color<2;++color)for(int pattern=0;pattern<3;++pattern)
    {
        unsigned char src[2080],saved[2080],dst[2080];
        memset(src,0xB7,sizeof(src));memset(dst,0xA6,sizeof(dst));
        ImageLoader::ResampleInfo_t i;
        i.m_pSrc=src+16;i.m_pDest=dst+16;
        i.m_nSrcWidth=shapes[shape][0];i.m_nSrcHeight=shapes[shape][1];i.m_nSrcDepth=shapes[shape][2];
        i.m_nDestWidth=mode==0?i.m_nSrcWidth:mode==1?i.m_nSrcWidth/2:i.m_nSrcWidth*2;
        i.m_nDestHeight=mode==1?i.m_nSrcHeight/2:i.m_nSrcHeight;
        i.m_nDestDepth=mode==1 && i.m_nSrcDepth>1?i.m_nSrcDepth/2:i.m_nSrcDepth;
        i.m_flSrcGamma=gamma[g][0];i.m_flDestGamma=gamma[g][1];i.m_nFlags=flags;
        i.m_flAlphaThreshhold=pattern==0?0.4f:0.7f;
        i.m_flAlphaHiFreqThreshhold=pattern==0?0.4f:0.25f;
        for(int c=0;c<4;++c){i.m_flColorScale[c]=color?0.35f+0.1f*c:1;i.m_flColorGoal[c]=color?0.2f*c:0;}
        for(int n=0;n<i.m_nSrcWidth*i.m_nSrcHeight*i.m_nSrcDepth;++n)
        for(int c=0;c<4;++c)
            src[16+n*4+c]=pattern==0?static_cast<unsigned char>(n*37+c*67+n/7):
                pattern==1?static_cast<unsigned char>((n+c)%2?255:0):static_cast<unsigned char>(c==3?128:127);
        memcpy(saved,src,sizeof(src));
        int ok=ImageLoader::ResampleRGBA8888(i);
        if(memcmp(saved,src,sizeof(src)))return 4;
        const bool expected=mode==0 || (mode==1 && shape!=3);
        if(bool(ok)!=expected)return 5;
        int bytes=ok?i.m_nDestWidth*i.m_nDestHeight*i.m_nDestDepth*4:0;
        for(int n=0;n<16;++n)if(dst[n]!=0xA6)return 6;
        for(int n=16+bytes;n<2080;++n)if(dst[n]!=0xA6)return 7;
        int header[]={shape,mode,flags,g,color,pattern,ok};
        if(fwrite(header,sizeof(header),1,out)!=1 || fwrite(dst,sizeof(dst),1,out)!=1)return 8;
        ++count;
    }
    if(fclose(out))return 9;
    printf("RGBA8888 reference: %d fixtures, all 64 flag combinations, 2D/volume/invalid shapes, gamma, color and alpha thresholds.\n",count);
}
