#include "vtf/vtf.h"
#include "bitmap/imageformat.h"
#include "mathlib/mathlib.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_processing.h"
#include "vtf_file.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d case %d\n",__LINE__,cases);exit(10);}}while(0)
int main(int argc,char **argv)
{
    int cases=0;CHECK(argc==2||argc==3);const int selected=argc==3?atoi(argv[2]):-1;MathLib_Init();FILE *out=fopen(argv[1],"wb");CHECK(out);
    if(selected>=0) {
        KernelInfo_t kernel={};ImageLoader::ComputeNiceFilterKernel(4,4,4,&kernel);
        char name[1024];snprintf(name,sizeof(name),"%s.kernel",argv[1]);FILE *k=fopen(name,"wb");CHECK(k);
        int count=kernel.m_nWidth*kernel.m_nHeight*kernel.m_nDepth;CHECK(fwrite(kernel.m_pKernel,4,count,k)==count);CHECK(!fclose(k));
        ImageLoader::CleanupNiceFilterKernel(&kernel);
    }
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB323232F,IMAGE_FORMAT_RGBA32323232F};
    const int dims[][3]={{4,4,1},{4,4,4},{16,8,1}};
    for(auto format:formats)for(int shape=0;shape<3;++shape)for(int frames:{1,3})
    for(int normal=0;normal<(format==IMAGE_FORMAT_RGBA8888?2:1);++normal)
    for(int mode=0;mode<8;++mode)for(int controls=0;controls<4;++controls)
    {
if(selected>=0 && cases!=selected){++cases;continue;}
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;CVTFResources resources;VTFFileMetadata metadata;
#else
        auto *t=CreateVTFTexture();CHECK(t);
#endif
        int flags=(shape==0?TEXTUREFLAGS_ENVMAP:0)|(normal?TEXTUREFLAGS_NORMAL:0)|TEXTUREFLAGS_EIGHTBITALPHA|TEXTUREFLAGS_PWL_CORRECTED;
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],format,flags,frames));
        unsigned random=777+cases;
        for(int i=0;i<t->ComputeTotalSize();++i){random=random*1664525u+1013904223u;t->ImageData()[i]=uint8(random>>24);}
        if(format!=IMAGE_FORMAT_RGBA8888)for(int i=0;i<t->ComputeTotalSize()/4;++i)reinterpret_cast<float*>(t->ImageData())[i]=float((i*17+cases)%255)/32.0f;
        VtfProcessingOptions options={};options.cbSize=sizeof(options);
        if(mode==1)options.flags0=VtfProcessingOptions::OPT_FILTER_NICE;
        if(mode==2)options.flags0=VtfProcessingOptions::OPT_MIP_ALPHATEST;
        if(mode==3||mode==5)options.flags0|=VtfProcessingOptions::OPT_SET_ALPHA_ONEOVERMIP;
        if(mode==4||mode==5)options.flags0|=VtfProcessingOptions::OPT_PREMULT_ALPHA_MIPFRACTION;
        if(mode==6)options.flags0=255;
        if(mode==7)options.flags0=VtfProcessingOptions::OPT_PREMULT_COLOR_ONEOVERMIP;
        options.minAlpha=17;options.fullAlphaAtMipLevel=2;
        for(int c=0;c<4;++c){options.clrDecayGoal[c]=uint8(c*71);options.numNotDecayMips[c]=uint8(c);options.fDecayExponentBase[c]=0.5f+c*0.125f;}
        const uint8 lod[4]={1,6,3,7};
#ifdef VTF_SOURCE_TEST
        if(mode==6)CHECK(resources.SetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS,lod,4));
#else
        if(mode==6)CHECK(t->SetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS,const_cast<uint8*>(lod),4));
        t->SetPostProcessingSettings(&options);t->SetAlphaTestThreshholds(0.3f,0.6f);
#endif
        if(format!=IMAGE_FORMAT_RGBA8888 && mode>=3 && mode<=5) {
#ifdef VTF_SOURCE_TEST
            std::vector<uint8> unchanged(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
            CHECK(!PostProcessVTF(*t,resources,options,metadata,true,LOOK_DOWN_Z,true,false));
            CHECK(!memcmp(unchanged.data(),t->ImageData(),unchanged.size()));CHECK(t->Flags()==flags);
#elif defined(VTF_NATIVE_OBJECT_TEST)
            std::vector<uint8> unchanged(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
            t->PostProcess(true,LOOK_DOWN_Z,true,false);
            CHECK(!memcmp(unchanged.data(),t->ImageData(),unchanged.size()));CHECK(t->Flags()==flags);
            DestroyVTFTexture(t);
#else
            DestroyVTFTexture(t);
#endif
            uint8 rejected[16384]={};CHECK(fwrite(rejected,1,sizeof(rejected),out)==sizeof(rejected));++cases;continue;
        }
        bool sphere=(mode%2)!=0,fix=(controls&1)!=0,loaded=(controls&2)!=0;
        LookDir_t direction=static_cast<LookDir_t>(mode%6);
        float reflectivity[3];
#ifdef VTF_SOURCE_TEST
        CHECK(PostProcessVTF(*t,resources,options,metadata,sphere,direction,fix,loaded,0.3f,0.6f));
        memcpy(reflectivity,metadata.reflectivity,12);
#else
        t->PostProcess(sphere,direction,fix,loaded);memcpy(reflectivity,t->Reflectivity().Base(),12);
#endif
        uint8 record[16384]={};int size=t->ComputeTotalSize();int actualFlags=t->Flags();CHECK(size+20<=sizeof(record));
        memcpy(record,&size,4);memcpy(record+4,&actualFlags,4);memcpy(record+8,reflectivity,12);memcpy(record+20,t->ImageData(),size);
        CHECK(fwrite(record,1,sizeof(record),out)==sizeof(record));
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage image;CHECK(image.Init(4,4,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_ENVMAP|TEXTUREFLAGS_NORMAL,1));
    for(int i=0;i<image.ComputeTotalSize();++i)image.ImageData()[i]=uint8(i*37);
    std::vector<uint8> saved(image.ImageData(),image.ImageData()+image.ComputeTotalSize());
    CVTFResources resources;uint8 invalidLOD[4]={31,0,31,0};CHECK(resources.SetResourceData(VTF_RSRC_TEXTURE_LOD_SETTINGS,invalidLOD,4));
    VtfProcessingOptions options={};options.cbSize=sizeof(options);options.flags0=VtfProcessingOptions::OPT_MIP_ALPHATEST;
    VTFFileMetadata metadata;metadata.reflectivity[0]=7;metadata.reflectivity[1]=8;metadata.reflectivity[2]=9;
    CHECK(!PostProcessVTF(image,resources,options,metadata,true,LOOK_DOWN_Z,true,false));
    CHECK(!memcmp(saved.data(),image.ImageData(),saved.size()));CHECK(image.Flags()==(TEXTUREFLAGS_ENVMAP|TEXTUREFLAGS_NORMAL));
    CHECK(options.flags0==VtfProcessingOptions::OPT_MIP_ALPHATEST);CHECK(metadata.reflectivity[0]==7&&metadata.reflectivity[1]==8&&metadata.reflectivity[2]==9);
#endif
    CHECK(!fclose(out));printf("%d postprocess cases\n",cases);
}
