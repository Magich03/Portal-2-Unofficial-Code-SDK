#include "bitmap/imageformat.h"
#include "mathlib/mathlib.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d failed, case %d\n",__LINE__,cases); return 10; } } while(0)
// Recompress RGBA corpus records through the actual legacy public API.
static int CompressCorpus(const char *inputPath,const char *outputPath)
{
    int cases=0;FILE *input=fopen(inputPath,"rb"),*out=fopen(outputPath,"wb");CHECK(input&&out);
    MathLib_Init();
    for(;;){
        unsigned h[6];size_t got=fread(h,1,sizeof(h),input);
        if(!got){CHECK(feof(input));break;}CHECK(got==sizeof(h));
        CHECK(h[0]==IMAGE_FORMAT_DXT1 && h[1]>=4 && h[1]<=4096 && h[1]%4==0);
        CHECK(h[3]==h[1]*h[1]*4 && h[4]==h[1]*h[1]/2 && h[5]==1);
        std::vector<unsigned char> rgba(h[3]),ignored(h[4]);
        CHECK(fread(rgba.data(),1,rgba.size(),input)==rgba.size());
        CHECK(fread(ignored.data(),1,ignored.size(),input)==ignored.size());
        const auto original=rgba;
        std::vector<unsigned char> encoded(h[4]+64,0xa7),again(h[4]+64,0xa7);
        CHECK(ImageLoader::ConvertImageFormat(rgba.data(),IMAGE_FORMAT_RGBA8888,encoded.data(),IMAGE_FORMAT_DXT1,h[1],h[1]));
        CHECK(ImageLoader::ConvertImageFormat(rgba.data(),IMAGE_FORMAT_RGBA8888,again.data(),IMAGE_FORMAT_DXT1,h[1],h[1]));
        CHECK(rgba==original && encoded==again);
        for(size_t i=h[4];i<encoded.size();++i)CHECK(encoded[i]==0xa7);
        CHECK(fwrite(h,sizeof(h),1,out)==1);
        CHECK(fwrite(rgba.data(),1,rgba.size(),out)==rgba.size());
        CHECK(fwrite(encoded.data(),1,h[4],out)==h[4]);++cases;
    }
    CHECK(cases>0);CHECK(!fclose(input));CHECK(!fclose(out));printf("%d corpus images compressed\n",cases);return 0;
}

static int LayoutProbe(const char *path)
{
    int cases=0;FILE *out=fopen(path,"w");CHECK(out);MathLib_Init();
    for(auto sf:{IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_ABGR8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGR888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_BGRX8888,IMAGE_FORMAT_A8})
    for(auto df:{IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT3,IMAGE_FORMAT_DXT5})
    for(int w:{1,2,4,8})for(int h:{1,2,4,8})
    {
        const int sourceBytes=w*h*ImageLoader::SizeInBytes(sf),bytes=ImageLoader::GetMemRequired(w,h,1,df,false);
        std::vector<unsigned char> a(4096,0xa7),b(4096,0x5b),encoded(256,0xce),again(256,0xce);
        for(int i=0;i<sourceBytes;++i)a[i]=b[i]=static_cast<unsigned char>(i*37+13);
        const auto original=a;
        const bool ok=ImageLoader::ConvertImageFormat(a.data(),sf,encoded.data(),df,w,h);
        CHECK(ImageLoader::ConvertImageFormat(b.data(),sf,again.data(),df,w,h)==ok);
        bool beyond=false;for(int i=bytes;i<256;++i)beyond|=encoded[i]!=0xce;
        int written=0;for(int i=0;i<bytes;++i)written+=encoded[i]!=0xce;
        int tile=-1,clamp=-1;unsigned char tileBlock[16]={},clampBlock[16]={};
        if(ok && sf==IMAGE_FORMAT_RGBA8888 && w<=4 && h<=4)
        {
            for(int mode=0;mode<2;++mode){unsigned char padded[64],expected[16]={};
                for(int y=0;y<4;++y)for(int x=0;x<4;++x){int sx=mode?(x<w?x:w-1):x%w,sy=mode?(y<h?y:h-1):y%h;memcpy(padded+(y*4+x)*4,a.data()+(sy*w+sx)*4,4);}
                CHECK(ImageLoader::ConvertImageFormat(padded,sf,expected,df,4,4));
                const int equal=!memcmp(expected,encoded.data(),bytes);if(mode){clamp=equal;memcpy(clampBlock,expected,bytes);}else{tile=equal;memcpy(tileBlock,expected,bytes);}
            }
        }
        fprintf(out,"{\"sf\":%d,\"df\":%d,\"w\":%d,\"h\":%d,\"ok\":%d,\"bytes\":%d,\"beyond\":%d,\"padding_sensitive\":%d,\"unchanged\":%d,\"tile\":%d,\"clamp\":%d,\"written\":%d,\"encoded\":\"",int(sf),int(df),w,h,int(ok),bytes,int(beyond),int(encoded!=again),int(a==original),tile,clamp,written);
        for(int i=0;i<bytes;++i)fprintf(out,"%02x",encoded[i]);
        fprintf(out,"\",\"tile_block\":\"");for(int i=0;i<16;++i)fprintf(out,"%02x",tileBlock[i]);
        fprintf(out,"\",\"clamp_block\":\"");for(int i=0;i<16;++i)fprintf(out,"%02x",clampBlock[i]);fprintf(out,"\"}\n");
        ++cases;
    }
    CHECK(!fclose(out));printf("%d layout cases\n",cases);return 0;
}

static int NormalProbe(const char *path)
{
    int cases=0;FILE *out=fopen(path,"wb");CHECK(out);MathLib_Init();
    for(int side:{1,2,4,8})for(int pattern=0;pattern<16;++pattern)
    {
        const int bytes=ImageLoader::GetMemRequired(side,side,1,IMAGE_FORMAT_DXT5,false);
        std::vector<unsigned char> source(side*side*4),encoded(bytes+32,0xa7),again(bytes+32,0xa7);
        for(unsigned i=0;i<source.size();++i)source[i]=static_cast<unsigned char>(pattern<4 ? (17+57*(i%4)+pattern*11) : (i*37+pattern*19));
        const auto original=source;
        ImageLoader::ConvertNormalMapARGB8888ToDXT5GA(source.data(),encoded.data(),side,side);
        ImageLoader::ConvertNormalMapARGB8888ToDXT5GA(source.data(),again.data(),side,side);
        CHECK(source==original);for(int i=bytes;i<bytes+32;++i)CHECK(encoded[i]==0xa7 && again[i]==0xa7);
        const unsigned header[]={unsigned(side),unsigned(pattern),unsigned(source.size()),unsigned(bytes),unsigned(encoded==again)};
        CHECK(fwrite(header,sizeof(header),1,out)==1);CHECK(fwrite(source.data(),1,source.size(),out)==source.size());CHECK(fwrite(encoded.data(),1,bytes,out)==unsigned(bytes));CHECK(fwrite(again.data(),1,bytes,out)==unsigned(bytes));++cases;
    }
    CHECK(!fclose(out));printf("%d normal encoding cases\n",cases);return 0;
}

static int ATIProbe(const char *path)
{
    int cases=0;FILE *out=fopen(path,"wb");CHECK(out);MathLib_Init();
    for(auto format:{IMAGE_FORMAT_ATI1N,IMAGE_FORMAT_ATI2N})for(int side:{1,2,4,8})for(int pattern=0;pattern<16;++pattern)
    {
        const int bytes=ImageLoader::GetMemRequired(side,side,1,format,false);
        std::vector<unsigned char> source(side*side*4),encoded(bytes+32,0xa7),again(bytes+32,0xa7);
        for(unsigned i=0;i<source.size();++i)source[i]=static_cast<unsigned char>(pattern<4 ? (17+57*(i%4)+pattern*11) : (i*37+pattern*19));
        const auto original=source;
        CHECK(ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_ARGB8888,encoded.data(),format,side,side));
        CHECK(ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_ARGB8888,again.data(),format,side,side));
        CHECK(source==original);for(int i=bytes;i<bytes+32;++i)CHECK(encoded[i]==0xa7 && again[i]==0xa7);
        const unsigned header[]={unsigned(format),unsigned(side),unsigned(pattern),unsigned(source.size()),unsigned(bytes),unsigned(encoded==again)};
        CHECK(fwrite(header,sizeof(header),1,out)==1);CHECK(fwrite(source.data(),1,source.size(),out)==source.size());
        CHECK(fwrite(encoded.data(),1,bytes,out)==unsigned(bytes));CHECK(fwrite(again.data(),1,bytes,out)==unsigned(bytes));++cases;
    }
    CHECK(!fclose(out));printf("%d ATI encoding cases\n",cases);return 0;
}
int main(int argc,char **argv)
{
    if(argc==3 && !strcmp(argv[1],"--ati"))return ATIProbe(argv[2]);
    if(argc==3 && !strcmp(argv[1],"--normal"))return NormalProbe(argv[2]);
    if(argc==3 && !strcmp(argv[1],"--layout"))return LayoutProbe(argv[2]);
    if(argc==3)return CompressCorpus(argv[1],argv[2]);
    int cases=0;CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);MathLib_Init();
    const ImageFormat formats[]={IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT3,IMAGE_FORMAT_DXT5,IMAGE_FORMAT_DXT1_ONEBITALPHA};
    for(int side:{4,8,16,32})for(int pattern=0;pattern<6;++pattern)for(auto format:formats)
    {
        std::vector<unsigned char> rgba(side*side*4);unsigned random=1234567+pattern;
        for(int y=0;y<side;++y)for(int x=0;x<side;++x)
        {
            auto *pixel=&rgba[(y*side+x)*4];random=random*1664525u+1013904223u;
            pixel[0]=static_cast<unsigned char>(pattern==0?0:pattern==1?255:pattern==2?x*255/(side-1):random>>24);
            pixel[1]=static_cast<unsigned char>(pattern==0?0:pattern==1?255:pattern==2?y*255/(side-1):random>>16);
            pixel[2]=static_cast<unsigned char>(pattern==0?0:pattern==1?255:pattern==2?127:random>>8);
            pixel[3]=static_cast<unsigned char>(pattern==4?((x+y)%2?0:255):pattern==5?random:255);
        }
        const int bytes=(side/4)*(side/4)*((format==IMAGE_FORMAT_DXT1 || format==IMAGE_FORMAT_DXT1_ONEBITALPHA)?8:16);
        std::vector<unsigned char> encoded(bytes+64,0xa7),again(bytes+64,0xa7);
        const auto original=rgba;
        const bool success=ImageLoader::ConvertImageFormat(rgba.data(),IMAGE_FORMAT_RGBA8888,encoded.data(),format,side,side);
        CHECK(success || format==IMAGE_FORMAT_DXT1_ONEBITALPHA);
        CHECK(ImageLoader::ConvertImageFormat(rgba.data(),IMAGE_FORMAT_RGBA8888,again.data(),format,side,side)==success);
        if(!success)for(int i=0;i<bytes;++i)CHECK(encoded[i]==0xa7);
        CHECK(rgba==original && encoded==again);
        for(int i=bytes;i<bytes+64;++i)CHECK(encoded[i]==0xa7);
        unsigned header[]={static_cast<unsigned>(format),static_cast<unsigned>(side),static_cast<unsigned>(pattern),static_cast<unsigned>(rgba.size()),static_cast<unsigned>(bytes),static_cast<unsigned>(success)};
        CHECK(fwrite(header,sizeof(header),1,out)==1);CHECK(fwrite(rgba.data(),1,rgba.size(),out)==rgba.size());CHECK(fwrite(encoded.data(),1,bytes,out)==static_cast<size_t>(bytes));
        ++cases;
    }
    CHECK(!fclose(out));printf("%d image compression cases\n",cases);return 0;
}
