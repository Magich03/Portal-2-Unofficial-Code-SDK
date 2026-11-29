#include "vtf/vtf.h"
#include "mathlib/mathlib.h"
#ifdef VTF_SOURCE_TEST
#include "vtf_image_storage.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d case %d\n",__LINE__,cases);exit(10);}}while(0)
int main(int argc,char **argv)
{
    int cases=0;CHECK(argc==2);MathLib_Init();FILE *out=fopen(argv[1],"wb");CHECK(out);
    for(int side:{1,2,4,8,16,32})for(int direction=0;direction<6;++direction)
    for(int frame=0;frame<3;++frame)for(int pattern=0;pattern<4;++pattern)
    {
#ifdef VTF_SOURCE_TEST
        CVTFImageStorage storage;auto *t=&storage;
#else
        auto *t=CreateVTFTexture();CHECK(t);
#endif
        CHECK(t->Init(side,side,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_ENVMAP,3));
        unsigned random=555+cases;
        for(int i=0;i<t->ComputeTotalSize();++i){random=random*1664525u+1013904223u;t->ImageData()[i]=uint8(random>>24);}
        for(int f=0;f<3;++f)for(int face=0;face<6;++face)for(int y=0;y<side;++y)for(int x=0;x<side;++x){
            auto *p=t->ImageData(f,face,0)+(y*side+x)*4;
            if(pattern==0)for(int c=0;c<4;++c)p[c]=uint8(17+c*61);
            if(pattern==1)for(int c=0;c<4;++c)p[c]=uint8(face*37+f*53+c*13);
            if(pattern==2){p[0]=uint8(x*7);p[1]=uint8(y*11);p[2]=uint8(face*41);p[3]=uint8((x+y+f)*17);}
        }
        std::vector<uint8> saved(t->ImageData(),t->ImageData()+t->ComputeTotalSize());
        uint8 record[8192];memset(record,0xAC,sizeof(record));
#ifdef VTF_SOURCE_TEST
        CHECK(t->GenerateHemisphereMap(record+16,side,side,static_cast<LookDir_t>(direction),frame));
#else
        t->GenerateHemisphereMap(record+16,side,side,static_cast<LookDir_t>(direction),frame);
#endif
        CHECK(!memcmp(saved.data(),t->ImageData(),saved.size()));CHECK(t->Flags()==TEXTUREFLAGS_ENVMAP);
        for(int i=0;i<16;++i)CHECK(record[i]==0xAC);
        for(int i=16+side*side*4;i<sizeof(record);++i)CHECK(record[i]==0xAC);
        if(pattern==0)for(int i=0;i<side*side*4;++i)CHECK(record[16+i]==uint8(17+(i%4)*61));
        CHECK(fwrite(record,1,sizeof(record),out)==sizeof(record));
        // Probe the ignored legacy dimensions with a buffer large enough for
        // its actual write, while requiring the source API to reject safely.
        uint8 mismatch[8192];memset(mismatch,0xCD,sizeof(mismatch));
#ifdef VTF_SOURCE_TEST
        CHECK(!t->GenerateHemisphereMap(mismatch,side+1,side+1,static_cast<LookDir_t>(direction),frame));
        for(auto v:mismatch)CHECK(v==0xCD);
        CHECK(!t->GenerateHemisphereMap(mismatch,side,side,static_cast<LookDir_t>(6),frame));
        CHECK(!t->GenerateHemisphereMap(mismatch,side,side,LOOK_DOWN_Z,3));
        CHECK(!t->GenerateHemisphereMap(nullptr,side,side,LOOK_DOWN_Z,frame));
        CHECK(t->GenerateHemisphereMap(t->ImageData(frame,0,0),side,side,static_cast<LookDir_t>(direction),frame));
        CHECK(!memcmp(t->ImageData(frame,0,0),record+16,side*side*4));
#elif defined(VTF_NATIVE_OBJECT_TEST)
        t->GenerateHemisphereMap(mismatch,side+1,side+1,static_cast<LookDir_t>(direction),frame);
        for(auto v:mismatch)CHECK(v==0xCD);
        t->GenerateHemisphereMap(mismatch,side,side,static_cast<LookDir_t>(6),frame);
        t->GenerateHemisphereMap(mismatch,side,side,LOOK_DOWN_Z,3);
        for(auto v:mismatch)CHECK(v==0xCD);
        t->GenerateHemisphereMap(t->ImageData(frame,0,0),side,side,static_cast<LookDir_t>(direction),frame);
        CHECK(!memcmp(t->ImageData(frame,0,0),record+16,side*side*4));
        DestroyVTFTexture(t);
#else
        t->GenerateHemisphereMap(mismatch,side+1,side+1,static_cast<LookDir_t>(direction),frame);
        CHECK(!memcmp(mismatch,record+16,side*side*4));
        for(int i=side*side*4;i<sizeof(mismatch);++i)CHECK(mismatch[i]==0xCD);
        DestroyVTFTexture(t);
#endif
        ++cases;
    }
    CHECK(!fclose(out));printf("%d hemisphere cases\n",cases);
}
