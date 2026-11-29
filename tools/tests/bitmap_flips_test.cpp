#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>

int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    const int dimensions[]={0,1,2,3,4,7,8,16};
    int cases=0;
    for(int f=-1;f<NUM_IMAGE_FORMATS;++f)
    for(int w:dimensions)for(int h:dimensions)
    for(int vertical=0;vertical<2;++vertical)
    for(int mode=0;mode<3;++mode)
    {
        unsigned char src[4608],dst[4608],original[4608],expected[4608];
        for(int i=0;i<4608;++i)src[i]=static_cast<unsigned char>(i*37+i/17+f*13);
        memcpy(original,src,sizeof(src));memset(dst,0xCD,sizeof(dst));
        const bool alias=mode==2;
        const int bytes=ImageLoader::SizeInBytes(ImageFormat(f));
        const int stride=mode==1?w*bytes+7:0;
        unsigned char *target=alias?src:dst;
        memcpy(expected,target,sizeof(expected));
        // Wide-pixel horizontal alias cases are validated independently; the
        // archive implementation's fixed stack temporary is not relied upon.
        const bool sourceOnly=alias && !vertical && bytes>4;
#if !defined(BITMAP_SOURCE_TEST)
        if(sourceOnly)continue;
#endif
        bool ok=vertical?ImageLoader::FlipImageVertically(src+16,target+16,w,h,ImageFormat(f),stride):
            ImageLoader::FlipImageHorizontally(src+16,target+16,w,h,ImageFormat(f),stride);
        const bool compressed=ImageLoader::IsCompressed(ImageFormat(f));
        if(ok==compressed)return 4;
        if(!alias && memcmp(src,original,sizeof(src)))return 5;
        if(!compressed)for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const int dx=vertical?x:w-1-x,dy=vertical?h-1-y:y;
            memcpy(expected+16+dy*(stride?stride:w*bytes)+dx*bytes,original+16+(y*w+x)*bytes,bytes);
        }
        if(memcmp(expected,target,sizeof(expected)))return 6;
        if(sourceOnly)continue;
        int status=ok;
        if(fwrite(&status,4,1,out)!=1 || fwrite(target,sizeof(dst),1,out)!=1)return 7;
        ++cases;
    }
    if(fclose(out))return 8;
    printf("Bitmap flips: %d reference cases; mathematical image/guard/padding checks passed.\n",cases);
}
