#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>

int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const float special[]={0.0f,1.0f,2.2f,2.4f,0.45454545f,0.1f,10.0f,-1.0f};
    for(int test=0;test<1000;++test)
    {
        const float sg=test<64?special[test/8]:float((test*13)%997+1)/97.0f;
        const float dg=test<64?special[test%8]:(test%11==0?sg:float((test*37)%991+1)/113.0f);
        unsigned char table[256];ImageLoader::ConstructGammaTable(table,sg,dg);
        if(sg>0 && dg>0) {
            if(table[0]!=0 || table[255]!=255)return 4;
            for(int i=1;i<256;++i)if(table[i]<table[i-1])return 5;
        }
        if(fwrite(table,sizeof(table),1,out)!=1)return 6;
        const int w=test%9==0?0:16,h=4,d=test%7==0?0:4;
        for(int mode=0;mode<4;++mode)
        {
            unsigned char src[1056],dst[1056],original[1056],expected[1056];
            for(int i=0;i<1056;++i)src[i]=static_cast<unsigned char>(i*37+i/7+test);
            memcpy(original,src,sizeof(src));memset(dst,0xCD,sizeof(dst));
            const bool alias=mode%2!=0, useGamma=mode>=2;
            unsigned char *target=alias?src:dst;
            memcpy(expected,target,sizeof(expected));
            if(useGamma)ImageLoader::GammaCorrectRGBA8888(src+16,target+16,w,h,d,sg,dg);
            else ImageLoader::GammaCorrectRGBA8888(src+16,target+16,w,h,d,table);
            if(useGamma && sg==dg) {
                if(!alias)memcpy(expected+16,original+16,w*h*(d>0?d:1)*4);
            } else for(int i=0;i<w*h*d;++i)for(int c=0;c<3;++c)
                expected[16+4*i+c]=table[original[16+4*i+c]];
            if(memcmp(expected,target,sizeof(expected)))return 7;
            if(!alias && memcmp(src,original,sizeof(src)))return 8;
            if(fwrite(target,sizeof(dst),1,out)!=1)return 9;
        }
    }
    if(fclose(out))return 10;
    puts("Gamma: 1000 tables and 4000 image cases; RGB mapping, alpha, source/guard preservation and positive-gamma monotonicity passed.");
}
