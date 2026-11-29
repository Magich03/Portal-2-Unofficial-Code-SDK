#include "vtf/vtf.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_image_storage.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed, case %d\n",__LINE__,cases);exit(10);}}while(0)
int main(int argc,char **argv) {
    int cases=0,rectangles=0;CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_DXT1,IMAGE_FORMAT_A8};
    const int dims[][3]={{1,1,1},{8,4,2},{8,8,1},{16,4,1}};
    const unsigned char settings[][2]={{0,0},{1,17},{2,0},{3,128},{255,255},{8,33}};
    for(auto format:formats)for(int shape=0;shape<4;++shape)for(int frames=1;frames<=2;++frames)
    for(int pattern=0;pattern<8;++pattern)for(int setting=0;setting<6;++setting)for(int op=0;op<3;++op) {
        if(format!=IMAGE_FORMAT_RGBA8888 && op)continue;
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;
#else
        IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
        const int initialFlags=(shape==2?TEXTUREFLAGS_ENVMAP:0)|TEXTUREFLAGS_CLAMPS|((pattern%3)<<12);
        CHECK(t->Init(dims[shape][0],dims[shape][1],dims[shape][2],format,initialFlags,frames));
        for(int i=0;i<t->ComputeTotalSize();++i)t->ImageData()[i]=static_cast<unsigned char>(i*31+cases);
        if(format==IMAGE_FORMAT_RGBA8888)for(int frame=0;frame<frames;++frame)for(int face=0;face<t->FaceCount();++face)for(int mip=0;mip<t->MipCount();++mip) {
            auto *data=t->ImageData(frame,face,mip);int size=t->ComputeMipSize(mip);
            for(int i=3;i<size;i+=4) {
                unsigned char a=255;
                switch(pattern) {
                case 0:a=255;break;case 1:a=0;break;case 2:a=((i/4)&1)?0:255;break;
                case 3:a=static_cast<unsigned char>((i/4)*17);break;case 4:a=frame?0:255;break;
                case 5:a=face?0:255;break;case 6:a=mip?0:255;break;case 7:a=(i==size-1&&mip==t->MipCount()-1)?128:255;break;
                }
                data[i]=a;
            }
        }
        VtfProcessingOptions options={};options.cbSize=sizeof(options);options.fullAlphaAtMipLevel=settings[setting][0];options.minAlpha=settings[setting][1];
        options.flags0=VtfProcessingOptions::OPT_MIP_ALPHATEST|(setting>=4?VtfProcessingOptions::OPT_SET_ALPHA_ONEOVERMIP:0);
#ifdef VTF_SOURCE_TEST
        if(op==1)t->PutOneOverMipLevelInAlpha();if(op==2)t->PremultAlphaWithMipFraction(options);
        t->ComputeAlphaFlags(options);
        if(format!=IMAGE_FORMAT_RGBA8888)CHECK(!(options.flags0&VtfProcessingOptions::OPT_MIP_ALPHATEST));
#else
        t->SetPostProcessingSettings(&options);
        if(op==1)t->PutOneOverMipLevelInAlpha();if(op==2)t->PremultAlphaWithMipFraction();
        t->ComputeAlphaFlags();
#endif
        unsigned record[]={unsigned(t->Flags()),unsigned(t->ComputeTotalSize()),unsigned(t->MipCount()),unsigned(op)};
        CHECK(fwrite(record,sizeof(record),1,out)==1);CHECK(fwrite(t->ImageData(),t->ComputeTotalSize(),1,out)==1);
#ifndef VTF_SOURCE_TEST
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage storage;auto *t=&storage;
#else
    IVTFTexture *t=CreateVTFTexture();CHECK(t);
#endif
    CHECK(t->Init(16,16,1,IMAGE_FORMAT_RGBA8888,0,1));
    const int positions[]={-17,-1,0,1,7,31};const int widths[]={0,1,2,7,17};
    for(int x:positions)for(int y:positions)for(int w:widths)for(int h:widths)for(int mip=0;mip<=8;++mip) {
        Rect_t src={x,y,w,h},dst={};t->ComputeMipLevelSubRect(&src,mip,&dst);
        CHECK(fwrite(&dst,sizeof(dst),1,out)==1);++rectangles;
#ifdef VTF_SOURCE_TEST
        Rect_t alias=src;t->ComputeMipLevelSubRect(&alias,mip,&alias);CHECK(!memcmp(&alias,&dst,sizeof(dst)));
#endif
    }
#ifdef VTF_SOURCE_TEST
    CVTFImageStorage unsupported;CHECK(unsupported.Init(8,8,1,IMAGE_FORMAT_A8,0,1));
    memset(unsupported.ImageData(),0x6b,unsupported.ComputeTotalSize());
    VtfProcessingOptions options={};unsupported.PutOneOverMipLevelInAlpha();unsupported.PremultAlphaWithMipFraction(options);
    for(int i=0;i<unsupported.ComputeTotalSize();++i)CHECK(unsupported.ImageData()[i]==0x6b);
    Rect_t src={1,2,3,4},dst={1,2,3,4};t->ComputeMipLevelSubRect(&src,-1,&dst);CHECK(!dst.x&&!dst.y&&!dst.width&&!dst.height);
#else
    DestroyVTFTexture(t);
#endif
    CHECK(!fclose(out));printf("%d alpha cases and %d mip rectangles\n",cases,rectangles);
}
