// Evaluation-only ICBC encoder; not linked into the SDK or game.
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#define ICBC_IMPLEMENTATION
#define ICBC_SIMD 0
#include "icbc.h"
// Score the bytes the decoder will see, including endpoint quantization and
// integer palette interpolation. This does not read any reference output.
static double ScoreBlock(const unsigned long *input, unsigned a, unsigned b, unsigned char *output)
{
    int palette[4][3]={};
    const unsigned endpoints[]={a,b};
    for(int i=0;i<2;++i){unsigned v=endpoints[i];int r=(v>>11)&31,g=(v>>5)&63,blue=v&31;
        palette[i][0]=(r<<3)|(r>>2);palette[i][1]=(g<<2)|(g>>4);palette[i][2]=(blue<<3)|(blue>>2);}
    int points=a>b?4:3;
    for(int c=0;c<3;++c){palette[2][c]=points==4?(2*palette[0][c]+palette[1][c])/3:(palette[0][c]+palette[1][c])/2;
        palette[3][c]=(palette[0][c]+2*palette[1][c])/3;}
    const double weights[]={0.3086000084877014,0.6093999743461609,0.0820000022649765};
    double total=0;std::uint32_t bits=0;
    for(int pixel=0;pixel<16;++pixel){double best=1e100;int index=0;
        for(int j=0;j<points;++j){double error=0;for(int c=0;c<3;++c){int d=int((input[pixel]>>(16-8*c))&255)-palette[j][c];error+=weights[c]*d*d;}
            if(error<best){best=error;index=j;}}
        total+=best;bits|=std::uint32_t(index)<<(2*pixel);}
    output[0]=static_cast<unsigned char>(a);output[1]=static_cast<unsigned char>(a>>8);
    output[2]=static_cast<unsigned char>(b);output[3]=static_cast<unsigned char>(b>>8);
    for(int i=0;i<4;++i)output[4+i]=static_cast<unsigned char>(bits>>(8*i));
    return total;
}
static bool EncodeBlock(const unsigned long *input,unsigned char *output)
{
    float pixels[64], weights[16];
    // ICBC scales residual vectors by these values before squaring.
    const float metric[3]={std::sqrt(0.3086000084877014f),std::sqrt(0.6093999743461609f),std::sqrt(0.0820000022649765f)};
    for(int i=0;i<16;++i){pixels[4*i]=((input[i]>>16)&255)/255.0f;pixels[4*i+1]=((input[i]>>8)&255)/255.0f;pixels[4*i+2]=(input[i]&255)/255.0f;pixels[4*i+3]=1.0f;weights[i]=1.0f;}
    double best=1e100;
    for(int quality=0;quality<=9;++quality)for(int mode=0;mode<2;++mode){
        unsigned char candidate[8],packed[8];
        icbc::compress_bc1(static_cast<icbc::Quality>(quality),pixels,weights,metric,mode!=0,false,candidate);
        unsigned a=candidate[0]|(unsigned(candidate[1])<<8),b=candidate[2]|(unsigned(candidate[3])<<8);
        double error=ScoreBlock(input,a,b,packed);
        if(error<best){best=error;for(int i=0;i<8;++i)output[i]=packed[i];}
    }
    // Refine quantized endpoints against the actual integer BC1 palette.
    // This uses input pixels only; the legacy output is never consulted.
    bool improved=true;
    while(improved){
        improved=false;
        unsigned endpoints[2]={unsigned(output[0])|(unsigned(output[1])<<8),unsigned(output[2])|(unsigned(output[3])<<8)};
        unsigned char chosen[8];
        for(int endpoint=0;endpoint<2;++endpoint)for(int channel=0;channel<3;++channel)for(int direction=-1;direction<=1;direction+=2){
            const int shifts[3]={11,5,0},limits[3]={31,63,31};int shift=shifts[channel];
            int value=int((endpoints[endpoint]>>shift)&limits[channel])+direction;
            if(value<0||value>limits[channel])continue;
            unsigned trial[2]={endpoints[0],endpoints[1]};
            trial[endpoint]=(trial[endpoint]&~(unsigned(limits[channel])<<shift))|(unsigned(value)<<shift);
            unsigned char packed[8];double error=ScoreBlock(input,trial[0],trial[1],packed);
            if(error<best){best=error;improved=true;for(int i=0;i<8;++i)chosen[i]=packed[i];}
        }
        if(improved)for(int i=0;i<8;++i)output[i]=chosen[i];
    }
    return true;
}

int main(int argc,char **argv)
{
    if(argc!=3)return 1; icbc::init(icbc::Decoder_D3D10);
    FILE *input=fopen(argv[1],"rb"),*output=fopen(argv[2],"wb");if(!input||!output)return 2;
    std::uint32_t h[6];int count=0;
    while(true)
    {
        const size_t headerBytes=fread(h,1,sizeof(h),input);
        if(!headerBytes){if(!feof(input))return 7;break;}
        if(headerBytes!=sizeof(h))return 3;
        if(h[1]<4||h[1]>4096||h[1]%4||h[3]!=h[1]*h[1]*4||h[4]>h[3])return 3;
        std::vector<unsigned char> rgba(h[3]),legacy(h[4]);
        if(fread(rgba.data(),1,rgba.size(),input)!=rgba.size()||fread(legacy.data(),1,legacy.size(),input)!=legacy.size())return 4;
        if(h[0]!=13||!h[5])continue;
        if(h[4]!=h[1]*h[1]/2)return 3;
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
    fclose(input);if(fclose(output))return 8;printf("%d DXT1 images\n",count);return count>0?0:9;
}
