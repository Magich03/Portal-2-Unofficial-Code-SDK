#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1],"wb"); if (!out) return 3;
    const int sides[] = {-1,0,1,2,3,4,5,8,9,16};
    for (int f = -1; f < NUM_IMAGE_FORMATS; ++f)
    for (int n : sides)
    for (int op = 0; op < 3; ++op)
    for (int alias = 0; alias < 2; ++alias)
    {
        unsigned char source[4128], dest[4128], original[4128];
        const int bytes=ImageLoader::SizeInBytes(ImageFormat(f));
        const bool wideTranspose=op==2 && bytes>4;
#if !defined(BITMAP_SOURCE_TEST)
        // The reference SwapAxes has a four-byte temporary and corrupts its
        // stack for wider pixels. Such cases have no defined oracle result.
        if(wideTranspose)continue;
#endif
        for (int i=0;i<4128;++i) source[i]=static_cast<unsigned char>((i*37+i/13+f*17)&255);
        memcpy(original,source,sizeof(source)); memset(dest,0xCD,sizeof(dest));
        unsigned char *target = alias ? source : dest;
        bool ok;
        if (op==0) ok=ImageLoader::RotateImageLeft(source+16,target+16,n,ImageFormat(f));
        else if(op==1) ok=ImageLoader::RotateImage180(source+16,target+16,n,ImageFormat(f));
        else { memcpy(target,source,sizeof(source)); ok=ImageLoader::SwapAxes(target+16,n,ImageFormat(f)); }
        if (ok == ImageLoader::IsCompressed(ImageFormat(f))) return 4;
        if(!alias && memcmp(source,original,sizeof(source)))return 5;
        for(int i=0;i<16;++i) {
            const bool sourceGuard=alias || op==2;
            if(target[i]!=(sourceGuard?original[i]:0xCD) ||
                target[4112+i]!=(sourceGuard?original[4112+i]:0xCD))return 6;
        }
        if(wideTranspose) {
            for(int y=0;y<n;++y)for(int x=0;x<n;++x)
                if(memcmp(target+16+(y*n+x)*bytes,original+16+(x*n+y)*bytes,bytes))return 12;
            ImageLoader::SwapAxes(target+16,n,ImageFormat(f));
            if(memcmp(target,original,sizeof(source)))return 13;
            continue;
        }
        int result=ok;
        if(fwrite(&result,4,1,out)!=1 || fwrite(target,sizeof(dest),1,out)!=1)return 7;
        if(op==2) {
            ImageLoader::SwapAxes(target+16,n,ImageFormat(f));
            if(memcmp(target,original,sizeof(source)))return 8;
        }
    }
    unsigned char known[]={0,1,2,3}, rotated[4]={};
    if(!ImageLoader::RotateImageLeft(known,rotated,2,IMAGE_FORMAT_I8))return 9;
    const unsigned char expected[]={1,3,0,2};
    if(memcmp(rotated,expected,4))return 10;
    if(fclose(out))return 11;
    puts("Bitmap orientation: 3600 reference cases; source additionally checks 120 wide-pixel cases; compressed rejection, source preservation, transpose involution and known rotation passed.");
}
