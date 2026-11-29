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
    CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);int cases=0;
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_A8,IMAGE_FORMAT_RGBA16161616F,IMAGE_FORMAT_DXT1};
    const int dims[][3]={{4,4,1},{8,4,2},{8,8,1},{16,8,1}};
    for(auto format:formats)for(int shape=0;shape<4;++shape)for(int frames=1;frames<=2;++frames)
    for(int low=0;low<3;++low)for(int custom=0;custom<3;++custom)
    {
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
        const int size=encoded.TellPut();CHECK(fwrite(&size,4,1,out)==1);CHECK(fwrite(encoded.Base(),size,1,out)==1);
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#else
        // Failed validation must not append a partial texture.
        CHECK(!WriteVTFFile(encoded,storage,resources,metadata,nullptr,1));CHECK(encoded.TellPut()==size);
#endif
        ++cases;
    }
    CHECK(!fclose(out));printf("%d complete VTF files serialized.\n",cases);
}
