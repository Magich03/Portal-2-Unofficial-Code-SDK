#include "bitmap/imageformat.h"
#include <cstdio>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    const int dims[] = {-7, -1, 0, 1, 2, 3, 4, 5, 7, 8, 16, 31, 64, 127, 1024, 65536};
    const int counts[] = {-1, 0, 1, 2, 3, 10};
    int cases = 0;
    for (int format = -1; format < NUM_IMAGE_FORMATS; ++format)
    for (int sample = 0; sample < 256; ++sample)
    for (int count : counts)
    {
        int w = dims[sample % 16], h = dims[sample / 16];
        int d = dims[(sample * 7 + format + 1) % 16];
        ImageFormat f = ImageFormat(format);
        int a = -123, b = -123, c = -123;
        int explicitSize = ImageLoader::GetMemRequired(w,h,d,count,f,&a);
        int noMips = ImageLoader::GetMemRequired(w,h,d,f,false,&b);
        int fullMips = ImageLoader::GetMemRequired(w,h,d,f,true,&c);
        if (explicitSize != ImageLoader::GetMemRequired(w,h,d,count,f)) return 4;
        if (noMips != ImageLoader::GetMemRequired(w,h,d,1,f) ||
            fullMips != ImageLoader::GetMemRequired(w,h,d,0,f)) return 5;
        int values[] = {explicitSize,a,noMips,b,fullMips,c,
            ImageLoader::GetMipMapLevelByteOffset(w,h,f,count,d),
            ImageLoader::GetMipMapLevelByteOffsetReverse(w,h,d,count,f,sample%8-1)};
        if (fwrite(values,sizeof(values),1,out)!=1) return 6;
        ++cases;
    }
    if (ImageLoader::GetMemRequired(8,8,1,IMAGE_FORMAT_RGBA8888,false)!=256 ||
        ImageLoader::GetMemRequired(8,8,1,IMAGE_FORMAT_RGBA8888,true)!=340 ||
        ImageLoader::GetMemRequired(8,8,1,IMAGE_FORMAT_DXT1,false)!=32 ||
        ImageLoader::GetMemRequired(8,8,1,IMAGE_FORMAT_DXT5,false)!=64 ||
        ImageLoader::GetMipMapLevelByteOffset(8,8,IMAGE_FORMAT_RGBA8888,1)!=256 ||
        ImageLoader::GetMipMapLevelByteOffsetReverse(8,8,1,4,IMAGE_FORMAT_RGBA8888,0)!=84) return 7;
    if (fclose(out)) return 8;
    printf("Bitmap memory: %d cases; overload, optional output and known allocation checks passed.\n",cases);
}
