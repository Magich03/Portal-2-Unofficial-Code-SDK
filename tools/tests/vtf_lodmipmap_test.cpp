#include "vtf/vtf.h"
#include "mathlib/mathlib.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_processing.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d failed, case %d\n",__LINE__,cases); exit(10); } } while(0)
int main(int argc,char **argv)
{
    int cases=0;CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);MathLib_Init();
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB323232F,IMAGE_FORMAT_RGBA32323232F};
    const int dims[][3]={{4,4,1},{64,8,1},{8,8,8},{32,32,1}};
    for(auto format:formats)for(int shape=0;shape<4;++shape)for(int frames:{1,3})for(int mode=5;mode<8;++mode)for(int setting=0;setting<6;++setting)
    {
        if(format!=IMAGE_FORMAT_RGBA8888 && (mode==2 || mode==3))continue;
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
        int flags=TEXTUREFLAGS_PWL_CORRECTED|TEXTUREFLAGS_SRGB|(shape==3?TEXTUREFLAGS_ENVMAP:0)|
            (mode%2?TEXTUREFLAGS_CLAMPS|TEXTUREFLAGS_CLAMPT|TEXTUREFLAGS_CLAMPU:0)|(mode==2?TEXTUREFLAGS_NORMAL:0);
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],format,flags,frames));
        for(int i=0;i<t->ComputeTotalSize();++i)t->ImageData()[i]=static_cast<uint8>(i*37+cases*13);
        if(format!=IMAGE_FORMAT_RGBA8888)for(int i=0;i<t->ComputeTotalSize()/4;++i)
            reinterpret_cast<float*>(t->ImageData())[i]=float((i*17+cases)%255)/32.0f;
        const uint8 lodSettings[6][4]={{0,0,0,0},{1,6,3,7},{4,1,2,0},{6,0,6,0},{30,1,30,1},{1,0,3,0}};
#ifdef VTF_SOURCE_TEST
        CVTFResources resources;
        if(setting)CHECK(resources.SetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS,lodSettings[setting],4));
#else
        if(setting)CHECK(t->SetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS,const_cast<uint8*>(lodSettings[setting]),4));
#endif
        std::vector<uint8> saved(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
        VtfProcessingOptions opts={};opts.cbSize=sizeof(opts);
        if(mode==1)opts.flags0=VtfProcessingOptions::OPT_FILTER_NICE;
        if(mode==3)opts.flags0=VtfProcessingOptions::OPT_NORMAL_DUDV;
        if(mode==4)opts.flags0=VtfProcessingOptions::OPT_MIP_ALPHATEST;
        if(mode==5)opts.flags0=15;
        if(mode==6)opts.flags0=255;
        if(mode==7)opts.flags0=VtfProcessingOptions::OPT_PREMULT_COLOR_ONEOVERMIP;
        for(int c=0;c<4;++c){opts.clrDecayGoal[c]=static_cast<uint8>(c*71);opts.numNotDecayMips[c]=static_cast<uint8>(c);opts.fDecayExponentBase[c]=0.5f+c*0.125f;}
#ifdef VTF_SOURCE_TEST
        CHECK(GenerateVTFMipmaps(*t,resources,opts,0.3f,0.6f));
#else
        t->SetPostProcessingSettings(&opts);t->SetAlphaTestThreshholds(0.3f,0.6f);t->GenerateMipmaps();
#endif
        CHECK(t->Flags()==(flags&~TEXTUREFLAGS_PWL_CORRECTED));
        for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face) {
            const auto offset=t->ImageData(frame,face,0)-t->ImageData();
            CHECK(!memcmp(t->ImageData(frame,face,0),saved.data()+offset,t->ComputeMipSize(0)));
        }
        CHECK(fwrite(t->ImageData(),1,t->ComputeTotalSize(),out)==static_cast<size_t>(t->ComputeTotalSize()));
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage invalid; CVTFResources resources; VtfProcessingOptions opts={};opts.cbSize=sizeof(opts);
    CHECK(invalid.Init(8,8,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_PWL_CORRECTED,1));
    memset(invalid.ImageData(),0x73,invalid.ComputeTotalSize());
    const uint8 invalidLod[4]={255,0,255,0};
    CHECK(resources.SetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS,invalidLod,2));
    CHECK(!GenerateVTFMipmaps(invalid,resources,opts));
    CHECK(resources.SetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS,invalidLod,4));
    CHECK(!GenerateVTFMipmaps(invalid,resources,opts));
    for(int i=0;i<invalid.ComputeTotalSize();++i)CHECK(invalid.ImageData()[i]==0x73);
    CHECK(invalid.Flags()==TEXTUREFLAGS_PWL_CORRECTED);
#endif
    CHECK(!fclose(out));printf("%d mipmap cases\n",cases);return 0;
}
