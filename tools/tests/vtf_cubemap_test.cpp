#include "vtf/vtf.h"
#include "mathlib/mathlib.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_image_storage.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d failed, case %d\n",__LINE__,cases); exit(10); } } while(0)
int main(int argc, char **argv)
{
    int cases=0; CHECK(argc==2); FILE *out=fopen(argv[1],"wb"); CHECK(out); MathLib_Init();
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_I8,IMAGE_FORMAT_UV88,IMAGE_FORMAT_RGBA16161616,IMAGE_FORMAT_RGBA32323232F};
    for (auto format:formats) for (int side:{1,2,3,4,7,8,16})
    for (int frames:{1,3}) for (bool cube:{false,true}) for (int pattern=0;pattern<3;++pattern)
    {
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage; auto *t=&storage;
#else
        IVTFTexture *t=CreateVTFTexture(); CHECK(t);
#endif
        int flags=TEXTUREFLAGS_CLAMPS|(cube?TEXTUREFLAGS_ENVMAP:0);
        CHECK(t->Init(side,side,1,format,flags,frames));
        unsigned random=1234567+cases;
        for(int i=0;i<t->ComputeTotalSize();++i) {
            random=random*1664525u+1013904223u;
            t->ImageData()[i]=static_cast<uint8>(pattern==0?i:pattern==1?random>>24:0x5a);
        }
        std::vector<uint8> original(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
        for(int pass=0;pass<2;++pass) {
#ifdef VTF_SOURCE_TEST
            CHECK(t->FixCubemapFaceOrientation());
#else
            t->FixCubemapFaceOrientation();
#endif
            CHECK(t->Flags()==flags);
            if(!cube || pattern==2) CHECK(!memcmp(original.data(),t->ImageData(),original.size()));
            CHECK(fwrite(t->ImageData(),1,t->ComputeTotalSize(),out)==static_cast<size_t>(t->ComputeTotalSize()));
        }
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage unsupported;
    CHECK(unsupported.Init(8,8,1,IMAGE_FORMAT_DXT1,TEXTUREFLAGS_ENVMAP,1));
    memset(unsupported.ImageData(),0xa7,unsupported.ComputeTotalSize());
    CHECK(!unsupported.FixCubemapFaceOrientation());
    for(int i=0;i<unsupported.ComputeTotalSize();++i) CHECK(unsupported.ImageData()[i]==0xa7);
    CHECK(unsupported.Init(8,8,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_ENVMAP,1,-1,false));
    CHECK(!unsupported.FixCubemapFaceOrientation());
#endif
    CHECK(!fclose(out)); printf("%d cubemap cases\n",cases); return 0;
}
