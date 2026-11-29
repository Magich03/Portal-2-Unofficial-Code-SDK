#include <thread>
#include <cstring>
#include <cstdio>
#include <vector>
#include "bitmap/imageformat.h"

#define CHECK(c) do { if(!(c)){std::fprintf(stderr,"line %d failed\n",__LINE__);return 1;} } while(0)

int main()
{
    // Exercise simultaneous first use of the encoder's shared tables.
    unsigned char input[64], concurrent[4][8];bool ok[4]={};
    for(unsigned i=0;i<64;++i)input[i]=static_cast<unsigned char>(i*37);
    std::thread threads[4];
    for(unsigned i=0;i<4;++i)threads[i]=std::thread([&,i]{ok[i]=ImageLoader::ConvertImageFormat(input,IMAGE_FORMAT_RGBA8888,concurrent[i],IMAGE_FORMAT_DXT1,4,4);});
    for(auto &thread:threads)thread.join();
    for(unsigned i=0;i<4;++i)CHECK(ok[i]&&!std::memcmp(concurrent[0],concurrent[i],8));
    unsigned cases=0;
    for(auto format:{IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT3,IMAGE_FORMAT_DXT5})
    {
        for(auto width:{1,2,4,8,32})for(auto height:{1,2,4,8,32})
        {
            std::vector<unsigned char> source(width*height*4+32);
            for(unsigned i=0;i<source.size();++i)source[i]=static_cast<unsigned char>(i*29+17);
            const auto original=source;
            const unsigned bytes=ImageLoader::GetMemRequired(width,height,1,format,false);
            std::vector<unsigned char> output(bytes+32,0xa7);
            CHECK(ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_RGBA8888,output.data()+16,format,width,height));
            CHECK(source==original);
            // BGRA must encode the same colors/alpha; BGRX must ignore X.
            auto bgra=original;auto opaque=original;
            for(int i=0;i<width*height;++i){bgra[4*i]=original[4*i+2];bgra[4*i+2]=original[4*i];opaque[4*i+3]=255;}
            std::vector<unsigned char> converted(bytes),opaqueExpected(bytes);
            CHECK(ImageLoader::ConvertImageFormat(bgra.data(),IMAGE_FORMAT_BGRA8888,converted.data(),format,width,height));
            CHECK(!std::memcmp(converted.data(),output.data()+16,bytes));
            CHECK(ImageLoader::ConvertImageFormat(opaque.data(),IMAGE_FORMAT_RGBA8888,opaqueExpected.data(),format,width,height));
            CHECK(ImageLoader::ConvertImageFormat(bgra.data(),IMAGE_FORMAT_BGRX8888,converted.data(),format,width,height));
            CHECK(converted==opaqueExpected);
            for(unsigned i=0;i<16;++i)CHECK(output[i]==0xa7 && output[16+bytes+i]==0xa7);
            CHECK(ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_RGBA8888,source.data(),format,width,height));
            CHECK(!std::memcmp(source.data(),output.data()+16,bytes));++cases;
        }
        for(int invalid:{-1,0,3,6,2147483647})
        {
            unsigned char output[32];std::memset(output,0xa7,sizeof(output));
            CHECK(!ImageLoader::ConvertImageFormat(input,IMAGE_FORMAT_RGBA8888,output,format,invalid,4));
            CHECK(!ImageLoader::ConvertImageFormat(input,IMAGE_FORMAT_RGBA8888,output,format,4,invalid));
            for(auto value:output)CHECK(value==0xa7);++cases;
        }
        unsigned char output[32];std::memset(output,0xa7,sizeof(output));
        CHECK(!ImageLoader::ConvertImageFormat(input,IMAGE_FORMAT_RGBA8888,output,format,4,4,16,0));
        CHECK(!ImageLoader::ConvertImageFormat(input,IMAGE_FORMAT_RGBA8888,output,format,4,4,0,16));
        CHECK(!ImageLoader::ConvertImageFormat(nullptr,IMAGE_FORMAT_RGBA8888,output,format,4,4));
        CHECK(!ImageLoader::ConvertImageFormat(input,IMAGE_FORMAT_RGBA8888,nullptr,format,4,4));
        for(auto value:output)CHECK(value==0xa7);
    }
    for(auto format:{IMAGE_FORMAT_ATI1N,IMAGE_FORMAT_ATI2N})for(int width:{1,2,4,8})for(int height:{1,2,4,8})
    {
        const int bytes=ImageLoader::GetMemRequired(width,height,1,format,false);
        std::vector<unsigned char> source(width*height*4+32,0xa7),output(bytes+32,0xa7),decoded(width*height*4);
        for(int i=0;i<width*height*4;i+=4){source[i]=17;source[i+1]=74;source[i+2]=131;source[i+3]=188;}
        const auto original=source;
        CHECK(ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_ARGB8888,output.data()+16,format,width,height));CHECK(source==original);
        CHECK(ImageLoader::ConvertImageFormat(output.data()+16,format,decoded.data(),IMAGE_FORMAT_BGRA8888,width,height));
        for(int i=0;i<width*height*4;i+=4){CHECK(decoded[i]==0 && decoded[i+3]==0);CHECK(decoded[i+2]==(format==IMAGE_FORMAT_ATI1N?131:74));CHECK(decoded[i+1]==(format==IMAGE_FORMAT_ATI1N?0:131));}
        for(int i=0;i<16;++i)CHECK(output[i]==0xa7 && output[16+bytes+i]==0xa7);
        CHECK(ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_ARGB8888,source.data(),format,width,height));CHECK(!std::memcmp(source.data(),output.data()+16,bytes));
        source=original;for(int i=0;i<width*height*4;i+=4){source[i]^=0xff;source[i+3]^=0xff;}
        std::vector<unsigned char> changed(bytes);CHECK(ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_ARGB8888,changed.data(),format,width,height));CHECK(!std::memcmp(changed.data(),output.data()+16,bytes));
        const auto saved=output;
        CHECK(!ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_RGBA8888,output.data()+16,format,width,height));
        CHECK(!ImageLoader::ConvertImageFormat(source.data(),IMAGE_FORMAT_ARGB8888,output.data()+16,format,width,height,width*4,0));CHECK(output==saved);++cases;
    }
    std::printf("%u compression layout cases plus concurrency and rejection checks pass\n",cases);
    return 0;
}
