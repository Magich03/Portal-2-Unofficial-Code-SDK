#include "vtf/vtf.h"
#include "mathlib/mathlib.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_image_storage.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"line %d case %d\n",__LINE__,cases);exit(10);} }while(0)
int main(int argc, char **argv)
{
    int cases=0; CHECK(argc==2); MathLib_Init(); FILE *out=fopen(argv[1],"wb"); CHECK(out);
    const int dims[][3]={{1,1,1},{4,4,4},{8,8,1},{16,8,1}};
    for(int shape=0;shape<4;++shape) for(int frames:{1,3}) for(int normal:{0,1}) for(int pattern=0;pattern<8;++pattern)
    {
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage; auto *t=&storage;
#else
        auto *t=CreateVTFTexture(); CHECK(t);
#endif
        int flags=(shape==2?TEXTUREFLAGS_ENVMAP:0)|(normal?TEXTUREFLAGS_NORMAL:0);
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],IMAGE_FORMAT_RGBA8888,flags,frames));
        unsigned random=1234567+cases;
        for(int i=0;i<t->ComputeTotalSize();++i) {random=random*1664525u+1013904223u;t->ImageData()[i]=uint8(random>>24);}
        for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face) {
            auto *data=t->ImageData(frame,face,0);
            for(int i=0;i<t->ComputeMipSize(0);i+=4) {
                if(pattern<4) data[i]=data[i+1]=data[i+2]=uint8(pattern==0?0:pattern==1?127:pattern==2?128:255);
                if(pattern==4){data[i]=255;data[i+1]=128;data[i+2]=128;}
                if(pattern==5){data[i]=17;data[i+1]=74;data[i+2]=131;}
                if(pattern==6) data[i+3]=0;
            }
        }
        std::vector<uint8> saved(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
#ifdef VTF_SOURCE_TEST
        CHECK(t->NormalizeTopMipLevel());
#else
        VtfProcessingOptions options={};options.cbSize=sizeof(options);t->SetPostProcessingSettings(&options);
        // No cube reorientation or mip generation: isolate native base normalization.
        t->PostProcess(false,LOOK_DOWN_Z,false,true);
#endif
        if(!normal) CHECK(!memcmp(saved.data(),t->ImageData(),saved.size()));
        for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face)for(int mip=0;mip<t->MipCount();++mip) {
            auto *data=t->ImageData(frame,face,mip);const auto *before=saved.data()+(data-t->ImageData());
            if(mip) CHECK(!memcmp(data,before,t->ComputeMipSize(mip)));
            else for(int i=3;i<t->ComputeMipSize(mip);i+=4) CHECK(data[i]==before[i]);
        }
        uint8 record[8192]={}; CHECK(t->ComputeTotalSize()+4<=sizeof(record));
        int size=t->ComputeTotalSize();memcpy(record,&size,4);memcpy(record+4,t->ImageData(),size);
        CHECK(fwrite(record,1,sizeof(record),out)==sizeof(record));
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage missing; CHECK(missing.Init(8,8,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_NORMAL,1,-1,false));CHECK(!missing.NormalizeTopMipLevel());
    CVTFImageStorage wrong; CHECK(wrong.Init(8,8,1,IMAGE_FORMAT_RGB888,TEXTUREFLAGS_NORMAL,1));CHECK(!wrong.NormalizeTopMipLevel());
#endif
    CHECK(!fclose(out));printf("%d base-mip normalization cases\n",cases);
}
