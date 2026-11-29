#include "vtf/vtf.h"
#include "mathlib/mathlib.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_image_storage.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed, case %d\n",__LINE__,cases);exit(10);}}while(0)
int main(int argc,char **argv) {
    int cases=0;CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);MathLib_Init();
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_DXT1};
    const int dims[][3]={{1,1,1},{4,4,4},{8,8,1},{16,8,1}};
    for(float gamma:{1.0f,1.8f,2.2f,2.4f}) {
    BuildGammaTable(2.2f,gamma,0.0f,2);
    CHECK(TextureToLinear(0)==0.0f && TextureToLinear(255)==1.0f);
    float previous=0;
    for(int value=0;value<256;++value) {
        float linear=TextureToLinear(value);CHECK(linear>=previous && linear<=1.0f);
        CHECK(fwrite(&linear,4,1,out)==1);previous=linear;
    }
    for(auto format:formats)for(int shape=0;shape<4;++shape)for(int frames:{1,3})for(int pattern=0;pattern<6;++pattern) {
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
        const int flags=(shape==2?TEXTUREFLAGS_ENVMAP:0)|TEXTUREFLAGS_CLAMPS|TEXTUREFLAGS_EIGHTBITALPHA;
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],format,flags,frames));
        unsigned random=1234567+cases;
        for(int i=0;i<t->ComputeTotalSize();++i){random=random*1664525u+1013904223u;t->ImageData()[i]=static_cast<unsigned char>(random>>24);}
        if(format==IMAGE_FORMAT_RGBA8888)for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face) {
            auto *data=t->ImageData(frame,face,0);
            for(int i=0;i<t->ComputeMipSize(0);i+=4) {
                if(pattern==0)data[i]=data[i+1]=data[i+2]=0;
                if(pattern==1)data[i]=data[i+1]=data[i+2]=255;
                if(pattern==2){data[i]=17;data[i+1]=83;data[i+2]=219;}
                if(pattern==3){data[i]=static_cast<unsigned char>(frame*71+face*17);data[i+1]=static_cast<unsigned char>(face*41);data[i+2]=static_cast<unsigned char>(frame*89);}
                if(pattern==4)data[i+3]=0;
                if(pattern==5)data[i+3]=255;
            }
        }
        std::vector<uint8> saved(t->ImageData(),t->ImageData()+t->ComputeTotalSize());Vector result;
#ifdef VTF_SOURCE_TEST
        CHECK(t->ComputeReflectivity(result));
#else
        t->ComputeReflectivity();result=t->Reflectivity();
#endif
        CHECK(t->Flags()==flags);CHECK(!memcmp(t->ImageData(),saved.data(),saved.size()));
        if(format!=IMAGE_FORMAT_RGBA8888)CHECK(result.x==0.2f&&result.y==0.2f&&result.z==0.2f);
        if(format==IMAGE_FORMAT_RGBA8888 && gamma==1.0f && pattern==2)CHECK(fabsf(result.x-17.0f/255)<0.000002f && fabsf(result.y-83.0f/255)<0.000002f && fabsf(result.z-219.0f/255)<0.000002f);
        CHECK(fwrite(result.Base(),12,1,out)==1);
        if(format==IMAGE_FORMAT_RGBA8888) {
            for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face) {
                auto *data=t->ImageData(frame,face,0);for(int i=3;i<t->ComputeMipSize(0);i+=4)data[i]^=255;
                for(int mip=1;mip<t->MipCount();++mip)memset(t->ImageData(frame,face,mip),0xe3,t->ComputeMipSize(mip));
            }
            Vector again;
#ifdef VTF_SOURCE_TEST
            CHECK(t->ComputeReflectivity(again));
#else
            t->ComputeReflectivity();again=t->Reflectivity();
#endif
            CHECK(!memcmp(result.Base(),again.Base(),12));
        }
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }}
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage missing;CHECK(missing.Init(8,8,1,IMAGE_FORMAT_RGBA8888,0,1,-1,false));Vector sentinel(7,8,9);CHECK(!missing.ComputeReflectivity(sentinel));CHECK(sentinel==Vector(7,8,9));
#endif
    CHECK(!fclose(out));printf("%d reflectivity cases\n",cases);
}
