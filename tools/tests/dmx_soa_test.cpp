#include "dmxloader/dmxelement.h"
#include "dmxloader/utlsoacontainer_serialization.h"
#include "tier1/utlsoacontainer.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <initializer_list>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d failed\n",__LINE__); exit(10); } } while(0)
static unsigned Hash(const void *p, size_t n) {
    unsigned h=2166136261u; const unsigned char *b=static_cast<const unsigned char *>(p);
    for(size_t i=0;i<n;++i) h=(h^b[i])*16777619u; return h;
}
int main(int argc,char **argv) {
    CHECK(argc==2); FILE *out=fopen(argv[1],"wb"); CHECK(out);
    for(int test=0;test<40;++test) {
        BeginDMXContext();
        CSOAContainer c,loaded;
        const int cols=1+test%9,rows=1+test%3,slices=1+test%2;
        for(int f=0;f<4;++f) c.SetAttributeType(f,static_cast<EAttributeDataType>(f), ((test+f)%3)!=0);
        c.AllocateData(cols,rows,slices); c.SetThreadMode(static_cast<SOAThreadMode_t>(test%4));
        // Add a separately allocated field after the main block exists.
        c.SetAttributeType(31,ATTRDATATYPE_FLOAT,true);
        for(int f: {0,1,2,3,31}) {
            const size_t size=f==1?12:f==3?sizeof(void*):4;
            const size_t bytes=c.HasAllocatedMemory(f)?((cols+3)&~3)*rows*slices*size:4*size;
            float *p=c.RowPtr<float>(f,0);
            for(size_t i=0;i<bytes/4;++i) p[i]=float(test*32+f)+float(i)/16;
        }
        CDmxElement *root=CreateDmxElement("snapshot");
        CHECK(SerializeCSOAContainer(&c,root));
        CHECK(UnserializeCSOAContainer(&loaded,root));
        CDmxElement *roundtrip=CreateDmxElement("snapshot");
        CHECK(SerializeCSOAContainer(&loaded,roundtrip));
        unsigned record[32]={}; int index=0;
        for(const char *key: {"version","num_columns","num_rows","num_slices","field_present_mask","thread_mode"}) {
            record[index++]=root->GetValue<int>(key);
            CHECK(root->GetValue<int>(key)==roundtrip->GetValue<int>(key));
        }
        const auto &types=root->GetArray<int>("attribute_types"); CHECK(types.Count()==32);
        record[index++]=Hash(types.Base(),types.Count()*4);
        for(const char *key: {"memory_data","constant_data"}) {
            const auto &a=root->GetArray<float>(key); const auto &b=roundtrip->GetArray<float>(key);
            CHECK(a.Count()==b.Count()); CHECK(!memcmp(a.Base(),b.Base(),a.Count()*4));
            record[index++]=a.Count(); record[index++]=Hash(a.Base(),a.Count()*4);
        }
#ifdef DMX_SOURCE_TEST
        root->SetValue("num_columns",INT_MAX); CHECK(!UnserializeCSOAContainer(&loaded,root));
        root->SetValue("num_columns",cols);
        root->AddAttribute("memory_data")->GetArrayForEdit<float>().RemoveAll();
        CHECK(!UnserializeCSOAContainer(&loaded,root));
#endif
        CHECK(fwrite(record,sizeof(record),1,out)==1);
        CleanupDMX(root); CleanupDMX(roundtrip); EndDMXContext(true);
    }
    CHECK(!fclose(out)); puts("40 SOA snapshots and roundtrips passed.");
}
