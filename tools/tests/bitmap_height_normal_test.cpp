#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <climits>
#include <limits>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    const int widths[] = {0,1,2,3,7,16,32}, heights[] = {0,1,2,5,16,32};
    const float scales[] = {0.0f,0.001f,0.5f,1.0f,10.0f,-1.0f,-8.5f};
    for (int w : widths) for (int h : heights) for (float scale : scales)
    for (int pattern = 0; pattern < 8; ++pattern)
    {
        unsigned char source[2080], saved[2080], dst[4128];
        memset(source, 0xDA, sizeof(source)); memset(dst, 0xAC, sizeof(dst));
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
        {
            const int i = y*w+x;
            unsigned char *p = source+16+i*2;
            switch (pattern)
            {
            case 0: p[0]=0; break;
            case 1: p[0]=255; break;
            case 2: p[0]=static_cast<unsigned char>(x*17); break;
            case 3: p[0]=static_cast<unsigned char>(y*29); break;
            case 4: p[0]=((x+y)&1)?255:0; break;
            case 5: p[0]=(x==w-1 || y==h-1)?255:0; break;
            case 6: p[0]=(x==0 && y==0)?255:0; break;
            default: p[0]=static_cast<unsigned char>(i*37+i/13+w*11+h*5); break;
            }
            p[1]=static_cast<unsigned char>(i*23+pattern);
        }
        memcpy(saved,source,sizeof(source));
        ImageLoader::ConvertIA88ImageToNormalMapRGBA8888(source+16,w,h,dst+16,scale);
        if(memcmp(saved,source,sizeof(source))) return 4;
        for(int i=0;i<16;++i) if(dst[i]!=0xAC) return 5;
        for(int i=16+w*h*4;i<4128;++i) if(dst[i]!=0xAC) return 6;
        for(int i=0;i<w*h;++i) if(dst[19+i*4]!=source[17+i*2]) return 7;
        if(fwrite(dst,sizeof(dst),1,out)!=1) return 8;
    }
#ifdef BITMAP_SOURCE_TEST
    unsigned char data[16], saved[16]; memset(data,0xBA,sizeof(data)); memcpy(saved,data,sizeof(data));
    ImageLoader::ConvertIA88ImageToNormalMapRGBA8888(data,-1,-1,data,1);
    ImageLoader::ConvertIA88ImageToNormalMapRGBA8888(data,INT_MAX,2,data,1);
    ImageLoader::ConvertIA88ImageToNormalMapRGBA8888(nullptr,1,1,data,1);
    ImageLoader::ConvertIA88ImageToNormalMapRGBA8888(data,1,1,nullptr,1);
    ImageLoader::ConvertIA88ImageToNormalMapRGBA8888(data,1,1,data,std::numeric_limits<float>::infinity());
    ImageLoader::ConvertIA88ImageToNormalMapRGBA8888(data,1,1,data,std::numeric_limits<float>::quiet_NaN());
    if(memcmp(data,saved,sizeof(data))) return 9;
#endif
    if(fclose(out)) return 10;
    puts("2352 IA88 normal-map cases: wrapping, non-square dimensions, signed bump strength, alpha and guards.");
}
