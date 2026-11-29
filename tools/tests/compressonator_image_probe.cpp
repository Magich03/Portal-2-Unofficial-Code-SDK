// Evaluation-only encoder. Not linked into the SDK or game.
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
float CompRGBBlock(unsigned long*,unsigned long[2],unsigned short,unsigned char,unsigned char,unsigned char,
    unsigned char[3][2],unsigned char*,unsigned char,bool,bool,unsigned char,float*,bool,unsigned char);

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
static bool EncodeBlock(const unsigned long *input, unsigned char *output)
{
    unsigned long block[16];for(int i=0;i<16;++i)block[i]=input[i];
    float weights[]={0.3086000084877014f,0.6093999743461609f,0.0820000022649765f};
    double best=1e100;
    for(int mode=0;mode<2;++mode)for(int refinement=0;refinement<2;++refinement)for(int steps=0;steps<=3;++steps)
    {
        unsigned char e[3][2]={},indices[16]={};unsigned long scratch[2]={};
        float error=CompRGBBlock(block,scratch,16,5,6,5,e,indices,
            static_cast<unsigned char>(mode+3),false,refinement!=0,static_cast<unsigned char>(steps),weights,false,128);
        if(!std::isfinite(error)||error<0)return false;
        unsigned a=((e[2][0]>>3)<<11)|((e[1][0]>>2)<<5)|(e[0][0]>>3);
        unsigned b=((e[2][1]>>3)<<11)|((e[1][1]>>2)<<5)|(e[0][1]>>3);
        if((mode==1&&a<=b)||(mode==0&&a>b)){unsigned t=a;a=b;b=t;}
        unsigned char packed[8];double decodedError=ScoreBlock(input,a,b,packed);
        if(decodedError<best){best=decodedError;for(int i=0;i<8;++i)output[i]=packed[i];}
    }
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
