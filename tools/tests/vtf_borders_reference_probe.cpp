#include "vtf/vtf.h"
#include "mathlib/mathlib.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
extern int *g_FaceVerts[6];
extern int *g_skybox_FaceVerts[6];
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d case %d\n",__LINE__,cases);exit(10);}}while(0)
int main(int argc,char **argv)
{
    int cases=0;CHECK(argc==2);MathLib_Init();FILE *out=fopen(argv[1],"wb");CHECK(out);
    for(int sky=0;sky<2;++sky)for(int face=0;face<6;++face) {
        int *vertices=sky?g_skybox_FaceVerts[face]:g_FaceVerts[face];
        printf("%s face %d: %d %d %d %d\n",sky?"sky":"cube",face,vertices[0],vertices[1],vertices[2],vertices[3]);
    }
    const ImageFormat formats[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_BGRA8888,IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT5,IMAGE_FORMAT_RGBA32323232F};
    const ImageFormat finals[]={IMAGE_FORMAT_RGBA8888,IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT3,IMAGE_FORMAT_DXT5};
    int changed=0;
    for(auto format:formats)for(int side:{1,2,4,8})for(int stage:{0,1,2})for(auto finalFormat:finals)
    for(int sky:{0,1})for(int frames:{1,3}) {
        auto *t=CreateVTFTexture();CHECK(t);CHECK(t->Init(side,side,1,format,TEXTUREFLAGS_ENVMAP,frames));
        unsigned random=777+cases;
        for(int i=0;i<t->ComputeTotalSize();++i){random=random*1664525u+1013904223u;t->ImageData()[i]=uint8(random>>24);}
        std::vector<uint8> saved(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
        const int size=t->ComputeTotalSize();CHECK(size+32<=32768);
        t->MatchCubeMapBorders(stage,finalFormat,sky!=0);
        bool differs=memcmp(saved.data(),t->ImageData(),size)!=0;
        bool expected= format==IMAGE_FORMAT_RGBA8888 && ((stage==1 && finalFormat!=IMAGE_FORMAT_DXT1 && finalFormat!=IMAGE_FORMAT_DXT5)||(stage!=1&&(finalFormat==IMAGE_FORMAT_DXT1||finalFormat==IMAGE_FORMAT_DXT5)));
        CHECK(differs==expected);CHECK(t->Flags()==TEXTUREFLAGS_ENVMAP);if(differs)++changed;
        uint8 record[32768]={};int header[]={format,side,stage,finalFormat,sky,frames,size,differs?1:0};memcpy(record,header,32);memcpy(record+32,t->ImageData(),size);
        CHECK(fwrite(record,1,sizeof(record),out)==sizeof(record));DestroyVTFTexture(t);++cases;
    }
    CHECK(!fclose(out));printf("%d border cases, %d changed\n",cases,changed);
}
