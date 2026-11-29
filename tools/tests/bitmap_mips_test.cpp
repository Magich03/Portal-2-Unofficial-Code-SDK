#include "bitmap/imageformat.h"
#include <cstdio>
#include <climits>
static unsigned state=0x56789123;
static int Random() {state=1664525*state+1013904223;return int(state&0x7fffffff);}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const int special[]={INT_MIN,-7,-1,0,1,2,3,7,8,9,1024,INT_MAX};
    for(int test=0;test<10000;++test)
    {
        int width=test<1728?special[test%12]:Random();
        int height=test<1728?special[(test/12)%12]:Random();
        int depth=test<1728?special[(test/144)%12]:Random();
        int levels=test%39-3;
        int w2=width,h2=height,w3=width,h3=height,d3=depth,a2=width,a3=width;
        int count=ImageLoader::GetNumMipMapLevels(width,height,depth);
        int expected=0;
        if(width>0 && height>0)
        {
            unsigned largest=unsigned(width>height?width:height);
            if(depth>0 && unsigned(depth)>largest)largest=unsigned(depth);
            for(;largest;largest/=2)++expected;
        }
        if(count!=expected)return 4;
        ImageLoader::GetMipMapLevelDimensions(&w2,&h2,levels);
        ImageLoader::GetMipMapLevelDimensions(w3,h3,d3,levels);
        ImageLoader::GetMipMapLevelDimensions(&a2,&a2,levels);
        ImageLoader::GetMipMapLevelDimensions(a3,a3,a3,levels);
        if(w3<1 || h3<1 || d3<1 || a3<1)return 5;
        if(levels<=0 && (w2!=width || h2!=height || a2!=width))return 6;
        if(levels>=31 && (w2!=1 || h2!=1 || w3!=1 || h3!=1 || d3!=1))return 7;
        int record[8]={count,w2,h2,w3,h3,d3,a2,a3};
        if(fwrite(record,sizeof(record),1,out)!=1)return 8;
    }
    if(fclose(out))return 9;
    puts("Bitmap mipmaps: 10000 dimension/level/alias cases; count and clamp invariants passed.");
}
