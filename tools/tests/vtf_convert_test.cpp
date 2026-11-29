#include "vtf/vtf.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_image_storage.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed, case %d\n",__LINE__,cases);exit(10);}}while(0)
struct Conversion {ImageFormat source,target;bool normal;};
int main(int argc,char **argv) {
    int cases=0;CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGR888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_I8,IMAGE_FORMAT_IA88,IMAGE_FORMAT_A8,IMAGE_FORMAT_RGB888_BLUESCREEN,IMAGE_FORMAT_BGR888_BLUESCREEN,IMAGE_FORMAT_BGR565,IMAGE_FORMAT_BGRX5551,IMAGE_FORMAT_BGRA5551,IMAGE_FORMAT_BGRA4444,IMAGE_FORMAT_ABGR8888,IMAGE_FORMAT_ARGB8888,IMAGE_FORMAT_BGRX8888,IMAGE_FORMAT_UV88,IMAGE_FORMAT_UVWQ8888,IMAGE_FORMAT_UVLX8888};
    std::vector<Conversion> conversions;
    for(auto source:formats)for(auto target:formats)conversions.push_back({source,target,false});
    for(auto target:{IMAGE_FORMAT_UV88,IMAGE_FORMAT_UVWQ8888,IMAGE_FORMAT_UVLX8888})conversions.push_back({IMAGE_FORMAT_RGBA8888,target,true});
    for(auto source:{IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT5})for(auto target:{IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_BGRA8888})conversions.push_back({source,target,false});
    for(auto target:{IMAGE_FORMAT_R32F,IMAGE_FORMAT_RGB323232F,IMAGE_FORMAT_RGBA16161616F,IMAGE_FORMAT_DEFAULT})conversions.push_back({IMAGE_FORMAT_RGBA8888,target,false});
    const int dims[][3]={{1,1,1},{8,4,2},{8,8,1},{16,4,1}};
    for(const auto &conversion:conversions)for(int shape=0;shape<4;++shape)for(int frames=1;frames<=2;++frames)for(int seed=0;seed<2;++seed) {
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
        const int flags=TEXTUREFLAGS_CLAMPT|(shape==2?TEXTUREFLAGS_ENVMAP:0)|(seed?TEXTUREFLAGS_EIGHTBITALPHA|TEXTUREFLAGS_NORMAL:TEXTUREFLAGS_ONEBITALPHA);
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],conversion.source,flags,frames));
        unsigned random=1234567+cases;
        for(int i=0;i<t->ComputeTotalSize();++i){random=random*1664525u+1013904223u;t->ImageData()[i]=static_cast<unsigned char>(random>>24);}
#ifdef VTF_SOURCE_TEST
        CHECK(t->ConvertImageFormat(conversion.target,conversion.normal));
#else
        t->ConvertImageFormat(conversion.target,conversion.normal);
#endif
        CHECK(t->Format()==(conversion.target==IMAGE_FORMAT_DEFAULT?IMAGE_FORMAT_RGBA8888:conversion.target));
        // Generic BGRX encoders leave X untouched. The archive scratch buffer
        // therefore exposes unspecified padding; source storage initializes it.
        // Direct BGRA copies and BGRX identity retain defined source X bytes.
        if(t->Format()==IMAGE_FORMAT_BGRX8888 && conversion.source!=IMAGE_FORMAT_BGRA8888 && conversion.source!=IMAGE_FORMAT_BGRX8888) {
            for(int i=3;i<t->ComputeTotalSize();i+=4) {
#ifdef VTF_SOURCE_TEST
                CHECK(t->ImageData()[i]==0);
#endif
                t->ImageData()[i]=0;
            }
        }
        unsigned record[]={unsigned(t->Format()),unsigned(t->Flags()),unsigned(t->ComputeTotalSize()),unsigned(t->MipCount()),unsigned(t->Width()),unsigned(t->Height()),unsigned(t->Depth()),unsigned(t->FrameCount())};
        CHECK(fwrite(record,sizeof(record),1,out)==1);CHECK(fwrite(t->ImageData(),t->ComputeTotalSize(),1,out)==1);
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage image;CHECK(image.Init(8,8,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_NORMAL,1));
    memset(image.ImageData(),0xa7,image.ComputeTotalSize());std::vector<uint8> saved(image.ImageData(),image.ImageData()+image.ComputeTotalSize());
    CHECK(!image.ConvertImageFormat(IMAGE_FORMAT_DXT1,false,true));
    CHECK(!image.ConvertImageFormat(IMAGE_FORMAT_BGR888,true));
    CHECK(!image.ConvertImageFormat(IMAGE_FORMAT_UNKNOWN));
    CHECK(image.Format()==IMAGE_FORMAT_RGBA8888 && image.Flags()==TEXTUREFLAGS_NORMAL && image.ComputeTotalSize()==saved.size());
    CHECK(!memcmp(image.ImageData(),saved.data(),saved.size()));
    CHECK(image.ConvertImageFormat(IMAGE_FORMAT_DXT5,false,true));
    CHECK(image.Init(8,8,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_NORMAL,1));
    for(int i=0;i<image.ComputeTotalSize();i+=4){auto *p=image.ImageData()+i;p[0]=17;p[1]=74;p[2]=131;p[3]=188;}
    CHECK(image.ConvertImageFormat(IMAGE_FORMAT_DXT5,false,true));CHECK(image.MipCount()==4 && image.ComputeTotalSize()==112);
    for(int mip=0;mip<4;++mip){uint8 decoded[64];
        CHECK(ImageLoader::ConvertImageFormat(image.ImageData(0,0,mip),IMAGE_FORMAT_DXT5,decoded,IMAGE_FORMAT_RGBA8888,4,4));
        for(int i=0;i<64;i+=4){CHECK(decoded[i]==0 && decoded[i+2]==0 && decoded[i+3]==131);CHECK(decoded[i+1]>=72 && decoded[i+1]<=76);}}
    for(auto format:{IMAGE_FORMAT_ATI1N,IMAGE_FORMAT_ATI2N})
    {
        CHECK(image.Init(8,8,1,IMAGE_FORMAT_ARGB8888,TEXTUREFLAGS_NORMAL|TEXTUREFLAGS_EIGHTBITALPHA,1));
        for(int i=0;i<image.ComputeTotalSize();i+=4){auto *p=image.ImageData()+i;p[0]=17;p[1]=74;p[2]=131;p[3]=188;}
        CHECK(image.ConvertImageFormat(format));CHECK(image.MipCount()==4 && image.Flags()==TEXTUREFLAGS_NORMAL);
        CHECK(image.ComputeTotalSize()==(format==IMAGE_FORMAT_ATI1N?56:112));
        for(int mip=0;mip<4;++mip){uint8 decoded[64];
            CHECK(ImageLoader::ConvertImageFormat(image.ImageData(0,0,mip),format,decoded,IMAGE_FORMAT_BGRA8888,4,4));
            for(int i=0;i<64;i+=4){CHECK(decoded[i]==0 && decoded[i+3]==0);CHECK(decoded[i+2]==(format==IMAGE_FORMAT_ATI1N?131:74));CHECK(decoded[i+1]==(format==IMAGE_FORMAT_ATI1N?0:131));}}
    }
    for(auto format:{IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT3,IMAGE_FORMAT_DXT5})
    {
        CHECK(image.Init(8,8,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_NORMAL,1));
        memset(image.ImageData(),0xa7,image.ComputeTotalSize());
        CHECK(image.ConvertImageFormat(format));CHECK(image.Format()==format && image.MipCount()==4);
        CHECK(image.ComputeTotalSize()==(format==IMAGE_FORMAT_DXT1?56:112));
        for(int mip=0;mip<4;++mip)
        {
            const uint8 *encoded=image.ImageData(0,0,mip);CHECK(encoded);
            // Decode color as a full block even when the logical mip is tiny.
            // BC2/BC3 color is four-color; a constant input still has identical
            // endpoints/interpolated color regardless of decoder mode here.
            uint8 decoded[64];
            if(format==IMAGE_FORMAT_DXT3)continue; // Native public decoder does not expose DXT3.
            CHECK(ImageLoader::ConvertImageFormat(encoded,format,decoded,IMAGE_FORMAT_RGBA8888,4,4));
            for(int i=0;i<64;++i)if(i%4!=3)CHECK(decoded[i]>=159 && decoded[i]<=175);
            for(int i=3;i<64;i+=4)CHECK(decoded[i]==(format==IMAGE_FORMAT_DXT1?255:167));
        }
    }
#endif
    CHECK(!fclose(out));printf("%d texture conversions\n",cases);
}
