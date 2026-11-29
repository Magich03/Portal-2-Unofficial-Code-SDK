#include "vtf/vtf.h"
#include "tier1/utlbuffer.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_file.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed\n",__LINE__);exit(10);}}while(0)
int main(int argc,char **argv)
{
    CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);int cases=0, queries=0;
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_A8,IMAGE_FORMAT_RGBA16161616F,IMAGE_FORMAT_DXT1};
    const int dims[][3]={{4,4,1},{8,4,2},{8,8,1},{16,8,1}};
    for(int headerOnlyBuffer=0;headerOnlyBuffer<=1;++headerOnlyBuffer)for(int skip=0;skip<=2;skip+=2)
    for(int minor=0;minor<=5;++minor)for(int sphere=0;sphere<=1;++sphere)
    for(auto format:formats)for(int shape=0;shape<4;++shape)for(int frames=1;frames<=2;++frames)
    for(int low=0;low<3;++low)for(int custom=0;custom<3;++custom)
    {
        if (minor < 3 && custom) continue;
        if (minor < 2 && dims[shape][2] != 1) continue;
        if (sphere && (shape != 2 || minor == 0 || minor == 5)) continue;
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;CVTFResources resources;VTFFileMetadata metadata;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],format,shape==2?TEXTUREFLAGS_ENVMAP:0,frames));
        for(int i=0;i<t->ComputeTotalSize();++i)t->ImageData()[i]=static_cast<unsigned char>(cases+i*17);
        const Vector reflectivity(0.125f,0.25f,0.75f);const float bump=0.5f+cases*0.125f;
        const ImageFormat lowFormat=low==1?IMAGE_FORMAT_RGBA8888:IMAGE_FORMAT_DXT1;
        const int lowSize=low?ImageLoader::GetMemRequired(4,4,1,lowFormat,false):0;
        std::vector<unsigned char> thumbnail(lowSize);
        for(int i=0;i<lowSize;++i)thumbnail[i]=static_cast<unsigned char>(cases+i*3);
        unsigned char resource[17];for(int i=0;i<17;++i)resource[i]=static_cast<unsigned char>(cases+i*7);
#ifdef VTF_SOURCE_TEST
        memcpy(metadata.reflectivity,reflectivity.Base(),12);metadata.bumpScale=bump;
        if(low){metadata.lowResWidth=4;metadata.lowResHeight=4;metadata.lowResFormat=lowFormat;}
        if(custom)CHECK(resources.SetResourceData(MK_VTF_RSRC_ID('C','R','C'),resource,4));
        if(custom==2)CHECK(resources.SetResourceData(VTF_RSRC_SHEET,resource,17));
#else
        t->SetReflectivity(reflectivity);t->SetBumpScale(bump);
        if(low){t->InitLowResImage(4,4,lowFormat);memcpy(t->LowResImageData(),thumbnail.data(),lowSize);}
        if(custom)CHECK(t->SetResourceData(MK_VTF_RSRC_ID('C','R','C'),resource,4));
        if(custom==2)CHECK(t->SetResourceData(VTF_RSRC_SHEET,resource,17));
#endif
        CUtlBuffer encoded;
        const int prefixes[]={0,7,16};const int prefix=prefixes[cases%3];
        for(int i=0;i<prefix;++i)encoded.PutChar(static_cast<char>(0xa0+i));
#ifdef VTF_SOURCE_TEST
        CHECK(WriteVTFFile(encoded,storage,resources,metadata,thumbnail.data(),thumbnail.size()));
#else
        CHECK(t->Serialize(encoded));
        // Every zero-prefix file is also accepted and reconstructed by the
        // reference reader, including resource and compressed-image payloads.
        if(!prefix)
        {
            IVTFTexture *loaded=CreateVTFTexture();CHECK(loaded);
            CUtlBuffer input(encoded.Base(),encoded.TellPut(),CUtlBuffer::READ_ONLY);
            CHECK(loaded->Unserialize(input));CHECK(loaded->ComputeTotalSize()==t->ComputeTotalSize());
            CHECK(!memcmp(loaded->ImageData(),t->ImageData(),t->ComputeTotalSize()));
            DestroyVTFTexture(loaded);
        }
#endif
        // Build historical fixtures explicitly from the independently verified
        // 7.5 writer: old headers omit resources, and old cubemaps may add a
        // discarded sphere-map face after each six-face frame/mip group.
        const auto *originalBytes=static_cast<const unsigned char *>(encoded.Base());
        auto read32=[](const unsigned char *p)->unsigned {return p[0]|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);};
        auto write32=[](unsigned char *p,unsigned v) {for(int b=0;b<4;++b)p[b]=static_cast<unsigned char>(v>>(8*b));};
        unsigned imageStart=0;
        const auto *oldHeader=originalBytes+prefix;
        for(unsigned r=0;r<read32(oldHeader+68);++r)
            if(read32(oldHeader+80+r*8)==VTF_LEGACY_RSRC_IMAGE) imageStart=read32(oldHeader+84+r*8);
        CHECK(imageStart);
        std::vector<unsigned char> historical(originalBytes,originalBytes+imageStart);
        if(minor<3) {
            const unsigned headerSize=minor<2?64:80;
            historical.resize(prefix+headerSize);
            write32(historical.data()+prefix+12,headerSize);
            if(minor>=2)write32(historical.data()+prefix+68,0);
            historical.insert(historical.end(),thumbnail.begin(),thumbnail.end());
        }
        write32(historical.data()+prefix+8,minor);
        const size_t payloadStart=historical.size();
        size_t cursor=imageStart;
        for(int mip=t->MipCount()-1;mip>=0;--mip)for(int frame=0;frame<frames;++frame) {
            const int bytes=t->ComputeMipSize(mip), group=bytes*t->FaceCount();
            historical.insert(historical.end(),originalBytes+cursor,originalBytes+cursor+group);cursor+=group;
            if(sphere)historical.insert(historical.end(),bytes,0xd7);
        }
        encoded.Purge();encoded.Put(historical.data(),static_cast<int>(historical.size()));
        const int headerBytes=read32(historical.data()+prefix+12);
        CUtlBuffer input(encoded.Base(),headerOnlyBuffer?prefix+headerBytes:encoded.TellPut(),CUtlBuffer::READ_ONLY);
        input.SeekGet(CUtlBuffer::SEEK_HEAD,prefix);
        unsigned record[64]={};
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage decoded;VTFFileMetadata decodedMetadata;VTFFileHeaderInfo info;
        CHECK(ReadVTFFileHeader(input,decoded,decodedMetadata,info));auto *loaded=&decoded;
        record[10]=decodedMetadata.lowResWidth;record[11]=decodedMetadata.lowResHeight;record[12]=decodedMetadata.lowResFormat;
        memcpy(record+13,decodedMetadata.reflectivity,12);memcpy(record+16,&decodedMetadata.bumpScale,4);
        record[17]=info.lowResBytes;
        for(const auto &entry:info.resources) {
            if(entry.tag==VTF_LEGACY_RSRC_LOW_RES_IMAGE)record[18]=entry.value;
            if(entry.tag==VTF_LEGACY_RSRC_IMAGE)record[19]=entry.value;
        }
        record[20]=decoded.ComputeMipSize(decoded.MipCount()-1);
        record[21]=static_cast<unsigned>(info.resources.size());
        for(size_t i=0;i<info.resources.size();++i)record[24+i]=info.resources[i].tag & ~RSRCF_MASK;
#else
        IVTFTexture *loaded=CreateVTFTexture();CHECK(loaded);CHECK(loaded->Unserialize(input,true,skip));
        record[10]=loaded->LowResWidth();record[11]=loaded->LowResHeight();record[12]=loaded->LowResFormat();
        memcpy(record+13,loaded->Reflectivity().Base(),12);float decodedBump=loaded->BumpScale();memcpy(record+16,&decodedBump,4);
        int lowOffset=0,lowBytes=0,imageOffset=0,imageBytes=0;
        loaded->LowResFileInfo(&lowOffset,&lowBytes);
        loaded->ImageFileInfo(0,0,loaded->MipCount()-1,&imageOffset,&imageBytes);
        record[17]=lowBytes;record[18]=lowOffset;record[19]=imageOffset;record[20]=imageBytes;
        record[21]=loaded->GetResourceTypes(record+24,32);
#endif
        record[0]=loaded->Width();record[1]=loaded->Height();record[2]=loaded->Depth();record[3]=loaded->FrameCount();
        record[4]=loaded->FaceCount();record[5]=loaded->MipCount();record[6]=loaded->Flags();record[7]=loaded->Format();
        record[8]=loaded->ComputeTotalSize();record[9]=input.TellGet();
        CHECK(loaded->ImageData()==nullptr);
        CHECK(loaded->Width()==t->Width() && loaded->Height()==t->Height() && loaded->Depth()==t->Depth());
        CHECK(loaded->ComputeTotalSize()==t->ComputeTotalSize());
        CHECK(record[9]==prefix+headerBytes);
        CHECK(fwrite(record,sizeof(record),1,out)==1);
        int lowQuery[2]={};
#ifdef VTF_SOURCE_TEST
        VTFLowResFileInfo(info,lowQuery,lowQuery+1);
#else
        loaded->LowResFileInfo(lowQuery,lowQuery+1);
#endif
        CHECK(fwrite(lowQuery,sizeof(lowQuery),1,out)==1);
        for(int frame=0;frame<loaded->FrameCount();++frame)for(int face=0;face<loaded->FaceCount();++face)
            for(int mip=0;mip<loaded->MipCount();++mip) {
                int query[2]={};
#ifdef VTF_SOURCE_TEST
                CHECK(VTFImageFileInfo(decoded,info,frame,face,mip,query,query+1));
#else
                loaded->ImageFileInfo(frame,face,mip,query,query+1);
#endif
                CHECK(query[1]==loaded->ComputeMipSize(mip));
                if(minor==5) {
                    CHECK(query[0]>=0 && query[0]+query[1]<=encoded.TellPut());
                    CHECK(!memcmp(static_cast<const unsigned char *>(encoded.Base())+query[0],t->ImageData(frame,face,mip),query[1]));
                }
                CHECK(fwrite(query,sizeof(query),1,out)==1);++queries;
            }
        for(int omit=0;omit<=loaded->MipCount();++omit) {
#ifdef VTF_SOURCE_TEST
            int bytes=VTFFileSize(decoded,info,omit);
#else
            int bytes=loaded->FileSize(omit);
#endif
            CHECK(bytes>0);if(minor==5 && !omit)CHECK(bytes==encoded.TellPut());
            CHECK(fwrite(&bytes,sizeof(bytes),1,out)==1);
        }
        if(minor==0 && shape==2) {
            int alias[2]={};
#ifdef VTF_SOURCE_TEST
            CHECK(VTFImageFileInfo(decoded,info,0,6,0,alias,alias+1));
#else
            loaded->ImageFileInfo(0,6,0,alias,alias+1);
#endif
            CHECK(fwrite(alias,sizeof(alias),1,out)==1);
        }
#ifdef VTF_SOURCE_TEST
        int invalidOffset=99,invalidSize=99;
        CHECK(!VTFImageFileInfo(decoded,info,-1,0,0,&invalidOffset,&invalidSize));
        CHECK(invalidOffset==0 && invalidSize==0);
        CHECK(!VTFImageFileInfo(decoded,info,0,decoded.FaceCount()+1,0,nullptr,nullptr));
        CHECK(!VTFImageFileInfo(decoded,info,0,0,decoded.MipCount(),nullptr,nullptr));
        CHECK(VTFFileSize(decoded,info,-1)==0 && VTFFileSize(decoded,info,decoded.MipCount()+1)==0);
        VTFFileHeaderInfo overflow=info;
        for(auto &entry:overflow.resources)if(entry.tag==VTF_LEGACY_RSRC_IMAGE)entry.value=0x7fffffffu;
        CHECK(!VTFImageFileInfo(decoded,overflow,0,0,0,&invalidOffset,&invalidSize));
        CHECK(invalidOffset==0 && invalidSize==0 && VTFFileSize(decoded,overflow,0)==0);
#endif
#ifdef VTF_SOURCE_TEST
        const int cuts[]={0,15,63,headerBytes-1};
        for(int cut:cuts) {
            CUtlBuffer incomplete(encoded.Base(),prefix+cut,CUtlBuffer::READ_ONLY);
            incomplete.SeekGet(CUtlBuffer::SEEK_HEAD,prefix);
            CHECK(!ReadVTFFileHeader(incomplete,decoded,decodedMetadata,info));
            CHECK(incomplete.TellGet()==prefix && decoded.Width()==t->Width() && decoded.ImageData()==nullptr);
        }
#else
        DestroyVTFTexture(loaded);DestroyVTFTexture(t);
#endif
        ++cases;
    }
    CHECK(!fclose(out));printf("%d VTF file-query cases; %d frame/face/mip queries.\n",cases,queries);
}
