#include "vtf/vtf.h"
#include "bitmap/imageformat.h"
#include "mathlib/mathlib.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_processing.h"
#include "vtf_file.h"
#include "tier1/utlbuffer.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d failed, case %d\n",__LINE__,cases); exit(10); } } while(0)
int main(int argc,char **argv)
{
    int cases=0;CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);MathLib_Init();
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_BGR888,IMAGE_FORMAT_BGR565};
    const int dims[][5]={{4,4,1,4,4},{16,8,1,4,2},{32,32,1,8,8},{8,8,4,2,2},{64,16,1,1,1}};
    for(auto format:formats)for(int shape=0;shape<5;++shape)for(int frames:{1,3})for(int pattern=0;pattern<4;++pattern)
    {
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
        int flags=(shape==2?TEXTUREFLAGS_ENVMAP:0)|TEXTUREFLAGS_CLAMPS;
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],IMAGE_FORMAT_RGBA8888,flags,frames));
        for(int i=0;i<t->ComputeTotalSize();++i)t->ImageData()[i]=static_cast<uint8>(pattern==0?0:pattern==1?255:i*37+cases*13);
        if(pattern==3)for(int i=3;i<t->ComputeMipSize(0);i+=4)t->ImageData()[i]=0;
        std::vector<uint8> original(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
        const int w=dims[shape][3],h=dims[shape][4];
        int bytes=ImageLoader::GetMemRequired(w,h,1,format,false);
#ifdef VTF_SOURCE_TEST
        VTFFileMetadata metadata;metadata.lowResWidth=static_cast<uint8>(w);metadata.lowResHeight=static_cast<uint8>(h);metadata.lowResFormat=format;
        std::vector<uint8> thumb(3,0xa3);
        CHECK(ConstructVTFLowResImage(*t,metadata,thumb));CHECK(thumb.size()==bytes);
        const uint8 *pixels=thumb.data();
        CVTFResources resources;CUtlBuffer encoded;CHECK(WriteVTFFile(encoded,*t,resources,metadata,pixels,thumb.size()));
        CVTFImageStorage loaded;CVTFResources loadedResources;VTFFileMetadata loadedMetadata;std::vector<uint8> loadedThumb;
        CHECK(ReadVTFFile(encoded,loaded,loadedResources,loadedMetadata,loadedThumb));
        CHECK(loadedThumb==thumb && loadedMetadata.lowResFormat==format && loadedMetadata.lowResWidth==w && loadedMetadata.lowResHeight==h);
#else
        t->InitLowResImage(w,h,format);CHECK(t->ConstructLowResImage());const uint8 *pixels=t->LowResImageData();CHECK(pixels);
#endif
        CHECK(t->Flags()==flags);CHECK(!memcmp(t->ImageData(),original.data(),original.size()));
        CHECK(fwrite(pixels,1,bytes,out)==static_cast<size_t>(bytes));
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage image;VTFFileMetadata metadata;metadata.lowResWidth=4;metadata.lowResHeight=4;metadata.lowResFormat=IMAGE_FORMAT_RGBA8888;
    std::vector<uint8> thumb(16,0x73),saved=thumb;
    CHECK(image.Init(8,8,1,IMAGE_FORMAT_BGRA8888,0,1));CHECK(ConstructVTFLowResImage(image,metadata,thumb));CHECK(thumb==saved);
    CHECK(image.Init(8,8,1,IMAGE_FORMAT_RGBA8888,0,1));metadata.lowResWidth=0;CHECK(!ConstructVTFLowResImage(image,metadata,thumb));CHECK(thumb==saved);
    metadata.lowResWidth=16;CHECK(!ConstructVTFLowResImage(image,metadata,thumb));CHECK(thumb==saved);
    metadata.lowResWidth=4;metadata.lowResFormat=IMAGE_FORMAT_RGB565;CHECK(!ConstructVTFLowResImage(image,metadata,thumb));CHECK(thumb==saved);
    metadata.lowResWidth=4;metadata.lowResFormat=IMAGE_FORMAT_DXT1_ONEBITALPHA;CHECK(!ConstructVTFLowResImage(image,metadata,thumb));CHECK(thumb==saved);
    memset(image.ImageData(),0,image.ComputeTotalSize());
    for(int i=3;i<image.ComputeTotalSize();i+=4)image.ImageData()[i]=255;
    metadata.lowResFormat=IMAGE_FORMAT_DXT1;CHECK(ConstructVTFLowResImage(image,metadata,thumb));CHECK(thumb.size()==8);
    uint8 decoded[64];CHECK(ImageLoader::ConvertImageFormat(thumb.data(),IMAGE_FORMAT_DXT1,decoded,IMAGE_FORMAT_RGBA8888,4,4));
    for(int i=0;i<64;++i)CHECK(decoded[i]==(i%4==3?255:0));
#endif
    CHECK(!fclose(out));printf("%d thumbnail cases\n",cases);return 0;
}
