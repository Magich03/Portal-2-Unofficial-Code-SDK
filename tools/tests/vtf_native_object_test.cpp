#include <type_traits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "vtf/vtf.h"
#include "tier1/utlbuffer.h"
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::exit(10);} } while(0)
static_assert(std::has_virtual_destructor<IVTFTexture>::value,"Native Portal 2 interface required");
int main()
{
    int cases=0;
    for(int shape=0;shape<3;++shape)for(int frames=1;frames<=3;++frames)
    {
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
        CHECK(t->Init(8,8,shape==1?4:1,IMAGE_FORMAT_RGBA8888,shape==2?TEXTUREFLAGS_ENVMAP:0,frames));
        CHECK(t->Width()==8&&t->Height()==8&&t->FrameCount()==frames);
        CHECK(t->IsCubeMap()==(shape==2));CHECK(t->IsVolumeTexture()==(shape==1));
        for(int i=0;i<t->ComputeTotalSize();++i)t->ImageData()[i]=static_cast<uint8>(i*17+cases);
        t->SetBumpScale(0.75f);t->SetReflectivity(Vector(0.125f,0.25f,0.5f));
        const uint32 tag=MK_VTF_RSRC_ID('C','R','C');uint32 crc=0x12345678;
        CHECK(t->SetResourceData(tag,&crc,sizeof(crc)));CHECK(t->HasResourceEntry(tag));
        t->InitLowResImage(4,4,IMAGE_FORMAT_RGBA8888);CHECK(t->ConstructLowResImage());
        CUtlBuffer file;CHECK(t->Serialize(file));CHECK(t->FileSize()==file.TellPut());
        IVTFTexture *loaded=CreateVTFTexture();CHECK(loaded);
        CUtlBuffer input(file.Base(),file.TellPut(),CUtlBuffer::READ_ONLY);CHECK(loaded->Unserialize(input));
        CHECK(loaded->ComputeTotalSize()==t->ComputeTotalSize());
        CHECK(!std::memcmp(loaded->ImageData(),t->ImageData(),t->ComputeTotalSize()));
        CHECK(loaded->BumpScale()==0.75f&&loaded->Reflectivity().z==0.5f);
        CHECK(loaded->LowResWidth()==4&&loaded->LowResHeight()==4);
        CHECK(!std::memcmp(loaded->LowResImageData(),t->LowResImageData(),64));
        size_t size=0;const void *data=loaded->GetResourceData(tag,&size);CHECK(data&&size==4&&!std::memcmp(data,&crc,4));
        for(int mip=0;mip<t->MipCount();++mip)for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face)
        {int offset=-1,bytes=-1;loaded->ImageFileInfo(frame,face,mip,&offset,&bytes);CHECK(bytes==t->ComputeMipSize(mip));CHECK(offset>=0&&offset+bytes<=file.TellPut());CHECK(!std::memcmp(static_cast<const uint8*>(file.Base())+offset,t->ImageData(frame,face,mip),bytes));}
        IVTFTexture *header=CreateVTFTexture();CHECK(header);CUtlBuffer headerInput(file.Base(),file.TellPut(),CUtlBuffer::READ_ONLY);
        CHECK(header->Unserialize(headerInput,true));CHECK(header->Width()==8&&header->ImageData()==nullptr);CHECK(header->HasResourceEntry(tag));
        DestroyVTFTexture(header);delete loaded;DestroyVTFTexture(t);++cases;
    }
    std::printf("native object: %d round trips, all frames/faces/mips verified\n",cases);return 0;
}
