// Evaluation-only encoder. Not linked into the SDK or game.
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#include "bc1_cmp.h"
static bool EncodeBlock(const unsigned long *input,unsigned char *output)
{
    static const bool initialized=bc1ToggleSIMD(0);(void)initialized;
    CMP_BC15Options options;SetDefaultBC15Options(&options);
    options.m_fquality=1.0f;options.m_bUseChannelWeighting=true;
    options.m_bUseAdaptiveWeighting=false;options.m_bUseAlpha=false;
    CGU_Vec4f pixels[16];
    for(int i=0;i<16;++i){pixels[i].r=((input[i]>>16)&255)/255.0f;pixels[i].g=((input[i]>>8)&255)/255.0f;pixels[i].b=(input[i]&255)/255.0f;pixels[i].a=1.0f;}
    const CGU_Vec2ui result=CompressBlockBC1_NORMALIZED(pixels,options);
    for(int i=0;i<4;++i){output[i]=static_cast<unsigned char>(result.x>>(8*i));output[i+4]=static_cast<unsigned char>(result.y>>(8*i));}
    return true;
}

int main(int argc,char **argv)
{
    if(argc!=3)return 1;
    FILE *input=fopen(argv[1],"rb"),*output=fopen(argv[2],"wb");if(!input||!output)return 2;
    std::uint32_t h[6];int count=0;
    while(fread(h,sizeof(h),1,input)==1)
    {
        if(h[1]<4||h[1]>4096||h[1]%4||h[3]!=h[1]*h[1]*4||h[4]>h[3])return 3;
        std::vector<unsigned char> rgba(h[3]),legacy(h[4]);
        if(fread(rgba.data(),1,rgba.size(),input)!=rgba.size()||fread(legacy.data(),1,legacy.size(),input)!=legacy.size())return 4;
        if(h[0]!=13||!h[5])continue;
        std::vector<unsigned char> encoded(h[4]);unsigned width=h[1];
        for(unsigned y=0;y<width;y+=4)for(unsigned x=0;x<width;x+=4)
        {
            unsigned long block[16];
            for(int by=0;by<4;++by)for(int bx=0;bx<4;++bx){const auto *p=&rgba[((y+by)*width+x+bx)*4];block[by*4+bx]=0xff000000UL|(static_cast<unsigned long>(p[0])<<16)|(static_cast<unsigned long>(p[1])<<8)|p[2];}
            if(!EncodeBlock(block,&encoded[((y/4)*(width/4)+x/4)*8]))return 5;
        }
        if(fwrite(h,sizeof(h),1,output)!=1||fwrite(rgba.data(),1,rgba.size(),output)!=rgba.size()||fwrite(encoded.data(),1,encoded.size(),output)!=encoded.size())return 6;
        ++count;
    }
    if(!feof(input))return 7;
    fclose(input);if(fclose(output))return 8;printf("%d DXT1 images\n",count);return count==24?0:9;
}
