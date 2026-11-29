#include "vtf/vtf.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_image_storage.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <cstring>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed\n",__LINE__);exit(10);}}while(0)
int main(int argc,char **argv)
{
    CHECK(argc==2); FILE *out=fopen(argv[1],"wb"); CHECK(out);
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_RGB888,IMAGE_FORMAT_A8,IMAGE_FORMAT_RGBA16161616F,
        IMAGE_FORMAT_R32F,IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT3,IMAGE_FORMAT_DXT5,IMAGE_FORMAT_ATI1N,IMAGE_FORMAT_ATI2N,IMAGE_FORMAT_DEFAULT};
    const int dimensions[][3]={{1,1,1},{2,4,0},{8,8,1},{8,4,4},{7,3,2},{16,16,1}};
    const int flags[]={0,TEXTUREFLAGS_NORMAL,TEXTUREFLAGS_NOMIP,TEXTUREFLAGS_NOMIP|TEXTUREFLAGS_PROCEDURAL,TEXTUREFLAGS_ENVMAP};
    const int counts[]={-1,1,3}; int cases=0;
    for(auto format:formats) for(auto &dims:dimensions) for(int flag:flags) for(int frames=1;frames<=2;++frames) for(int count:counts)
    {
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage; auto *t=&storage;
#else
        IVTFTexture *t=CreateVTFTexture(); CHECK(t);
#endif
        int record[128]={}; int n=0;
        const bool ok=t->Init(dims[0],dims[1],dims[2],format,flag,frames,count);record[n++]=ok;
        if(ok) {
            record[n++]=t->Width(); record[n++]=t->Height(); record[n++]=t->Depth();
            record[n++]=t->MipCount(); record[n++]=t->FaceCount(); record[n++]=t->FrameCount();
            record[n++]=t->Format(); record[n++]=t->Flags(); record[n++]=t->ComputeTotalSize();
            record[n++]=t->IsCubeMap();record[n++]=t->IsNormalMap();record[n++]=t->IsVolumeTexture();
            unsigned hash=2166136261u;
            for(int mip=0;mip<t->MipCount();++mip) {
                int w,h,d;t->ComputeMipLevelDimensions(mip,&w,&h,&d);
                record[n++]=w;record[n++]=h;record[n++]=d;record[n++]=t->ComputeMipSize(mip);
                record[n++]=t->ComputeFaceSize(mip);record[n++]=t->RowSizeInBytes(mip);record[n++]=t->FaceSizeInBytes(mip);
                for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face) {
                    auto *p=t->ImageData(frame,face,mip);auto *end=t->ImageData(frame,face,mip,w-1,h-1,d-1);
                    hash=(hash^static_cast<unsigned>(p-t->ImageData()))*16777619u;
                    hash=(hash^static_cast<unsigned>(end-t->ImageData()))*16777619u;
                    CHECK(p>=t->ImageData() && p+t->ComputeMipSize(mip)<=t->ImageData()+t->ComputeTotalSize());
                }
            }
            record[n++]=static_cast<int>(hash);
            record[n++]=t->ComputeMipSize(t->MipCount()+1);
#ifdef VTF_SOURCE_TEST
            CHECK(!t->ImageData(-1,0,0));CHECK(!t->ImageData(0,0,t->MipCount()));
            const int oldSize=t->ComputeTotalSize();
            CHECK(!t->Init(INT_MAX,INT_MAX,INT_MAX,IMAGE_FORMAT_RGBA8888,0,1));
            CHECK(t->ComputeTotalSize()==oldSize);
#endif
            // Init reuses a sufficiently large allocation, including its bytes.
            memset(t->ImageData(),0x5a,t->ComputeTotalSize());
            CHECK(t->Init(2,2,1,IMAGE_FORMAT_RGBA8888,0,1,1));
            for(int i=0;i<16;++i) {
                // Only compare preserved bytes when the initial allocation was large enough.
                if(record[9]>=16) CHECK(t->ImageData()[i]==0x5a);
            }
            record[n++]=t->ComputeTotalSize();
            CHECK(n<=128);
        }
        CHECK(fwrite(record,sizeof(record),1,out)==1);++cases;
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
    }
    CHECK(!fclose(out));printf("%d texture storage cases passed.\n",cases);
}
