#include "vtf/vtf.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#define CHECK(x) do{if(!(x))std::exit(10);}while(0)
static void Snapshot(const char *label,IVTFTexture *t)
{
    uint32 types[32]={};unsigned count=t->GetResourceTypes(types,32);
    int off=-1,size=-1;t->LowResFileInfo(&off,&size);
    std::printf("%s dims=%d,%d,%d size=%d low=%d,%d resources=%u bump=%g reflect=%g\n",label,t->Width(),t->Height(),t->Depth(),t->FileSize(),off,size,count,t->BumpScale(),t->Reflectivity().x);
    for(unsigned i=0;i<count&&i<32;++i){size_t bytes=0;void *data=t->GetResourceData(types[i],&bytes);std::printf(" resource=%x present=%d flagged=%d data=%d size=%zu\n",types[i],t->HasResourceEntry(types[i]),t->HasResourceEntry(types[i]|RSRCF_HAS_NO_DATA_CHUNK),data!=nullptr,bytes);}
}
int main()
{
    IVTFTexture *t=CreateVTFTexture();CHECK(t);
    CHECK(t->Init(8,8,1,IMAGE_FORMAT_RGBA8888,0,1));std::memset(t->ImageData(),127,t->ComputeTotalSize());Snapshot("init",t);
    uint32 crc=123;CHECK(t->SetResourceData(MK_VTF_RSRC_ID('C','R','C'),&crc,4));
    unsigned char block[17]={};CHECK(t->SetResourceData(VTF_RSRC_SHEET,block,17));Snapshot("custom",t);
    t->InitLowResImage(4,4,IMAGE_FORMAT_RGBA8888);std::memset(t->LowResImageData(),32,64);Snapshot("thumbnail",t);
    CUtlBuffer file;CHECK(t->Serialize(file));Snapshot("serialized",t);
    IVTFTexture *loaded=CreateVTFTexture();CUtlBuffer input(file.Base(),file.TellPut(),CUtlBuffer::READ_ONLY);CHECK(loaded->Unserialize(input));Snapshot("loaded",loaded);
    loaded->SetResourceData(VTF_RSRC_SHEET,nullptr,0);Snapshot("deleted",loaded);
    loaded->SetBumpScale(0.75f);loaded->SetReflectivity(Vector(0.125f,0.25f,0.5f));
    CHECK(loaded->Init(4,4,1,IMAGE_FORMAT_RGBA8888,0,1));Snapshot("reinit",loaded);
    DestroyVTFTexture(loaded);DestroyVTFTexture(t);return 0;
}
