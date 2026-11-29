#include "vtf/vtf.h"
#include "tier1/utlbuffer.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_file.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
static char context[160];
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed: %s\n",__LINE__,context);exit(10);}}while(0)
int main(int argc,char **argv)
{
    CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);int cases=0, corrected=0;
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_A8,IMAGE_FORMAT_RGBA16161616F,IMAGE_FORMAT_DXT1};
    const int dims[][3]={{4,4,1},{8,4,2},{8,8,1},{16,8,1}};
    for(int skip=0;skip<3;++skip)for(int shortFile=0;shortFile<=1;++shortFile)
    for(int minor=0;minor<=5;++minor)for(int sphere=0;sphere<=1;++sphere)
    for(auto format:formats)for(int shape=0;shape<4;++shape)for(int frames=1;frames<=2;++frames)
    for(int low=0;low<3;++low)for(int custom=0;custom<3;++custom)
    {
        snprintf(context,sizeof(context),"minor=%d sphere=%d format=%d shape=%d frames=%d low=%d custom=%d skip=%d short=%d",minor,sphere,format,shape,frames,low,custom,skip,shortFile);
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
        const bool legacyAmbiguous=skip>0 && !shortFile && !sphere && shape==2 && minor>=1 && minor<5;
        const int retainedBytes=t->ComputeFaceSize(skip)*t->FaceCount()*frames;
        if(shortFile)historical.resize(payloadStart+retainedBytes+(sphere?retainedBytes/6:0));
        encoded.Purge();encoded.Put(historical.data(),static_cast<int>(historical.size()));
        CUtlBuffer input(encoded.Base(),encoded.TellPut(),CUtlBuffer::READ_ONLY);
        input.SeekGet(CUtlBuffer::SEEK_HEAD,prefix);
        unsigned record[64]={};
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage decoded;CVTFResources decodedResources;VTFFileMetadata decodedMetadata;std::vector<uint8> decodedLow;
        CHECK(ReadVTFFile(input,decoded,decodedResources,decodedMetadata,decodedLow,skip));
        auto *loaded=&decoded;
        record[10]=decodedMetadata.lowResWidth;record[11]=decodedMetadata.lowResHeight;record[12]=decodedMetadata.lowResFormat;
        memcpy(record+13,decodedMetadata.reflectivity,12);memcpy(record+16,&decodedMetadata.bumpScale,4);
        const void *lowData=decodedLow.data();
#else
        IVTFTexture *loaded=CreateVTFTexture();CHECK(loaded);CHECK(loaded->Unserialize(input,false,skip));
        record[10]=loaded->LowResWidth();record[11]=loaded->LowResHeight();record[12]=loaded->LowResFormat();
        memcpy(record+13,loaded->Reflectivity().Base(),12);float decodedBump=loaded->BumpScale();memcpy(record+16,&decodedBump,4);
        const void *lowData=loaded->LowResImageData();
#endif
        record[0]=loaded->Width();record[1]=loaded->Height();record[2]=loaded->Depth();record[3]=loaded->FrameCount();
        record[4]=loaded->FaceCount();record[5]=loaded->MipCount();record[6]=loaded->Flags();record[7]=loaded->Format();
        record[8]=loaded->ComputeTotalSize();record[9]=input.TellGet();
        CHECK(loaded->ComputeTotalSize()==retainedBytes);
        bool pixelsMatch=true;
        for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face)
            for(int mip=0;mip<loaded->MipCount();++mip)
                pixelsMatch &= !memcmp(loaded->ImageData(frame,face,mip),t->ImageData(frame,face,mip+skip),loaded->ComputeMipSize(mip));
#if defined(VTF_SOURCE_TEST) || defined(VTF_NATIVE_OBJECT_TEST)
        CHECK(pixelsMatch);
#else
        if(legacyAmbiguous)CHECK(!pixelsMatch);else CHECK(pixelsMatch);
#endif
        if(legacyAmbiguous)++corrected;
        if(lowSize) CHECK(!memcmp(lowData,thumbnail.data(),lowSize));
        if(!legacyAmbiguous) {
        CHECK(fwrite(record,sizeof(record),1,out)==1);
        CHECK(fwrite(loaded->ImageData(),loaded->ComputeTotalSize(),1,out)==1);
        if(lowSize)CHECK(fwrite(lowData,lowSize,1,out)==1);
        for(int r=0;r<custom;++r) {
            const uint32 type=r==0?MK_VTF_RSRC_ID('C','R','C'):VTF_RSRC_SHEET;size_t bytes=0;
#ifdef VTF_SOURCE_TEST
            const void *payload=decodedResources.GetResourceData(type,&bytes);
#else
            const void *payload=loaded->GetResourceData(type,&bytes);
#endif
            CHECK(payload && bytes==(r==0?4:17));CHECK(!memcmp(payload,resource,bytes));
            CHECK(fwrite(payload,bytes,1,out)==1);
        }
        }
#ifdef VTF_SOURCE_TEST
        CUtlBuffer incomplete(encoded.Base(),static_cast<int>(payloadStart)+retainedBytes-1,CUtlBuffer::READ_ONLY);
        incomplete.SeekGet(CUtlBuffer::SEEK_HEAD,prefix);
        CHECK(!ReadVTFFile(incomplete,decoded,decodedResources,decodedMetadata,decodedLow,skip));
        CHECK(incomplete.TellGet()==prefix);
        CHECK(decoded.ComputeTotalSize()==retainedBytes);
        CUtlBuffer invalidSkip(encoded.Base(),encoded.TellPut(),CUtlBuffer::READ_ONLY);
        invalidSkip.SeekGet(CUtlBuffer::SEEK_HEAD,prefix);
        CHECK(!ReadVTFFile(invalidSkip,decoded,decodedResources,decodedMetadata,decodedLow,t->MipCount()));
        CHECK(invalidSkip.TellGet()==prefix);
#else
        DestroyVTFTexture(loaded);DestroyVTFTexture(t);
#endif
        ++cases;
    }
    CHECK(!fclose(out));printf("%d skipped-mip VTF files decoded; %d legacy cubemap corrections tested separately.\n",cases,corrected);
}
