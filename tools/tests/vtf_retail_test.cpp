#include "vtf/vtf.h"
#include "tier1/utlbuffer.h"
#include "tier1/checksum_md5.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_file.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed: %s\n",__LINE__,path);return 10;}}while(0)
static void Digest(const void *data, size_t bytes, unsigned char *out) {
    MD5Context_t context;MD5Init(&context);MD5Update(&context,static_cast<const unsigned char *>(data),static_cast<unsigned>(bytes));MD5Final(out,&context);
}
int main(int argc,char **argv) {
    if(argc!=3)return 2;
    FILE *list=fopen(argv[1],"r"),*out=fopen(argv[2],"wb");if(!list||!out)return 3;
    char path[2048];int files=0;
    while(fgets(path,sizeof(path),list)) {
        path[strcspn(path,"\r\n")]=0;if(!path[0])continue;
        FILE *f=fopen(path,"rb");CHECK(f);fseek(f,0,SEEK_END);int size=ftell(f);CHECK(size>0);rewind(f);
        std::vector<unsigned char> bytes(size);CHECK(fread(bytes.data(),size,1,f)==1);fclose(f);
        CUtlBuffer input(bytes.data(),size,CUtlBuffer::READ_ONLY);
        unsigned record[32]={};
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage image;CVTFResources resources;VTFFileMetadata metadata;std::vector<uint8> low;
        CHECK(ReadVTFFile(input,image,resources,metadata,low));auto *t=&image;
        record[10]=metadata.lowResWidth;record[11]=metadata.lowResHeight;record[12]=metadata.lowResFormat;
        memcpy(record+13,metadata.reflectivity,12);memcpy(record+16,&metadata.bumpScale,4);
        const void *lowData=low.data();size_t lowBytes=low.size();
        auto &dictionary=resources;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);CHECK(t->Unserialize(input));
        record[10]=t->LowResWidth();record[11]=t->LowResHeight();record[12]=t->LowResFormat();
        memcpy(record+13,t->Reflectivity().Base(),12);float bump=t->BumpScale();memcpy(record+16,&bump,4);
        const void *lowData=t->LowResImageData();size_t lowBytes=(t->LowResWidth()&&t->LowResHeight())?ImageLoader::GetMemRequired(t->LowResWidth(),t->LowResHeight(),1,t->LowResFormat(),false):0;
        auto &dictionary=*t;
#endif
        record[0]=t->Width();record[1]=t->Height();record[2]=t->Depth();record[3]=t->FrameCount();
        record[4]=t->FaceCount();record[5]=t->MipCount();record[6]=t->Flags();record[7]=t->Format();
        record[8]=t->ComputeTotalSize();record[9]=input.TellGet();record[17]=static_cast<unsigned>(lowBytes);record[18]=bytes[56];
        CHECK(fwrite(record,sizeof(record),1,out)==1);
        // Absent mip levels are uninitialized in the historical loader. Compare
        // all stored levels, and separately verify deterministic source padding.
        unsigned char hashes[32];MD5Context_t imageDigest;MD5Init(&imageDigest);
        CHECK(bytes[56]<=t->MipCount());
        for(int frame=0;frame<t->FrameCount();++frame)for(int face=0;face<t->FaceCount();++face)
            for(int mip=0;mip<bytes[56];++mip)MD5Update(&imageDigest,t->ImageData(frame,face,mip),t->ComputeMipSize(mip));
        MD5Final(hashes,&imageDigest);Digest(lowData,lowBytes,hashes+16);
#ifdef VTF_SOURCE_TEST
        for(int frame=0;frame<t->FrameCount();++frame)for(int face=0;face<t->FaceCount();++face)
            for(int mip=bytes[56];mip<t->MipCount();++mip) {
                const auto *data=t->ImageData(frame,face,mip);
                for(int i=0;i<t->ComputeMipSize(mip);++i)CHECK(data[i]==0);
            }
#endif
        CHECK(fwrite(hashes,sizeof(hashes),1,out)==1);
        unsigned types[MAX_RSRC_DICTIONARY_ENTRIES];unsigned count=dictionary.GetResourceTypes(types,MAX_RSRC_DICTIONARY_ENTRIES);CHECK(count<=MAX_RSRC_DICTIONARY_ENTRIES);
        std::vector<unsigned> custom;
        for(unsigned i=0;i<count;++i)if(types[i]!=VTF_LEGACY_RSRC_IMAGE&&types[i]!=VTF_LEGACY_RSRC_LOW_RES_IMAGE)custom.push_back(types[i]);
        std::sort(custom.begin(),custom.end());count=static_cast<unsigned>(custom.size());CHECK(fwrite(&count,4,1,out)==1);
        for(auto type:custom) {
            size_t length=0;const void *data=dictionary.GetResourceData(type,&length);CHECK(data&&length);
            unsigned length32=static_cast<unsigned>(length);Digest(data,length,hashes);
            CHECK(fwrite(&type,4,1,out)==1);CHECK(fwrite(&length32,4,1,out)==1);CHECK(fwrite(hashes,16,1,out)==1);
        }
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++files;
        if(files%100==0){printf("decoded %d retail textures\n",files);fflush(stdout);}
    }
    fclose(list);CHECK(!fclose(out));printf("%d retail textures decoded\n",files);
}
