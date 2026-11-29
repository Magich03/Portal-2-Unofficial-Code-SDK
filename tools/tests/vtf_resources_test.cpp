#include "vtf/vtf.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_resources.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed\n",__LINE__);exit(10);}}while(0)
static unsigned Hash(const void *data,size_t size)
{
    unsigned hash=2166136261u;const auto *bytes=static_cast<const unsigned char *>(data);
    for(size_t i=0;i<size;++i) hash=(hash^bytes[i])*16777619u;
    return hash;
}
int main(int argc,char **argv)
{
    CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);
    const int sizes[]={1,2,3,4,5,16,64};
    for(int seed=0;seed<32;++seed)
    {
#ifdef VTF_SOURCE_TEST
        CVTFResources resources;auto *t=&resources;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
        for(int step=0;step<36;++step)
        {
            const int index=(step%12*7)%12;
            const uint32 type=(index+1)*0x10101;
            int size=sizes[(index+seed)%7];unsigned char input[64];
            for(int i=0;i<64;++i)input[i]=static_cast<unsigned char>(i*13+seed+step);
            const void *data=input;
            if(step>=24)size=0;
            else if(step>=12)
            {
                if(index%2)data=nullptr;
                else if(size>4)size=3;
            }
            void *set=t->SetResourceData(type|0x80000000u,data,size);
            CHECK((set!=nullptr)==(size!=0));
            unsigned record[64]={};uint32 types[16];for(auto &v:types)v=0xcccccccc;
            const unsigned count=t->GetResourceTypes(types,16);CHECK(count<=12);record[0]=count;
            for(unsigned i=0;i<count;++i)
            {
                size_t bytes=999;void *p=t->GetResourceData(types[i]|0xff000000u,&bytes);CHECK(p);
                record[1+i]=types[i];record[13+i]=static_cast<unsigned>(bytes);record[25+i]=Hash(p,bytes);
                record[37+i]=t->HasResourceEntry(types[i]);
                CHECK(t->GetResourceData(types[i],nullptr)==p);
            }
            CHECK(types[count]==0xcccccccc);
            record[49]=t->HasResourceEntry(type|0x80000000u);
            size_t missing=999;CHECK(!t->GetResourceData(0xfffffe,&missing));CHECK(missing==0);
            const int capacities[]={-1,0,1,3};
            for(int k=0;k<4;++k)
            {
                uint32 partial[16];for(auto &v:partial)v=0xcccccccc;
                record[50+k]=t->GetResourceTypes(partial,capacities[k]);
                record[54+k]=Hash(partial,sizeof(partial));
            }
            CHECK(fwrite(record,sizeof(record),1,out)==1);
        }
        // Verify the reference's stale inline flag, and the source correction,
        // separately from the compatible-operation comparison records.
        unsigned char transition[8]={1,2,3,4,5,6,7,8};
        CHECK(t->SetResourceData(0x123456,transition,4));
        CHECK(t->SetResourceData(0x123456,transition,8));
        size_t bytes=0;void *p=t->GetResourceData(0x123456,&bytes);CHECK(p);
#if defined(VTF_SOURCE_TEST) || defined(VTF_NATIVE_OBJECT_TEST)
        CHECK(bytes==8 && !memcmp(p,transition,8));
        // Aliased updates and copies across dictionary insertions own their data.
        CHECK(t->SetResourceData(0x111111,p,8));
        p=t->GetResourceData(0x111111,&bytes);CHECK(bytes==8);
        CHECK(t->SetResourceData(0x111111,static_cast<unsigned char *>(p)+1,3));
        p=t->GetResourceData(0x111111,&bytes);CHECK(bytes==3 && !memcmp(p,transition+1,3));
        CHECK(!t->SetResourceData(0x111111,nullptr,static_cast<size_t>(INT_MAX)+1));
        CHECK(t->GetResourceData(0x111111,&bytes) && bytes==3);
#else
        CHECK(bytes==4);
#endif
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
    }
    CHECK(!fclose(out));puts("1152 resource operations and inline transition checks passed.");
}
