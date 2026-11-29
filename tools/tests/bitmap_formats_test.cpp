#include "bitmap/imageformat_declarations.h"
#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <cstddef>

static_assert(sizeof(ImageFormatInfo_t)==12,"Verified Windows x86 format-info layout");
static_assert(offsetof(ImageFormatInfo_t,m_nNumBytes)==4,"Format-info byte count offset");
static_assert(offsetof(ImageFormatInfo_t,m_nNumStencilBits)==10,"Format-info stencil offset");

static_assert(IMAGE_FORMAT_DEFAULT == -2 && IMAGE_FORMAT_UNKNOWN == -1, "Portal 2 selection sentinels");
static_assert(IMAGE_FORMAT_RGBA8888 == 0, "Stable engine format value");
static_assert(IMAGE_FORMAT_ABGR8888 == 1, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGB888 == 2, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGR888 == 3, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGB565 == 4, "Stable engine format value");
static_assert(IMAGE_FORMAT_I8 == 5, "Stable engine format value");
static_assert(IMAGE_FORMAT_IA88 == 6, "Stable engine format value");
static_assert(IMAGE_FORMAT_P8 == 7, "Stable engine format value");
static_assert(IMAGE_FORMAT_A8 == 8, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGB888_BLUESCREEN == 9, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGR888_BLUESCREEN == 10, "Stable engine format value");
static_assert(IMAGE_FORMAT_ARGB8888 == 11, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGRA8888 == 12, "Stable engine format value");
static_assert(IMAGE_FORMAT_DXT1 == 13, "Stable engine format value");
static_assert(IMAGE_FORMAT_DXT3 == 14, "Stable engine format value");
static_assert(IMAGE_FORMAT_DXT5 == 15, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGRX8888 == 16, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGR565 == 17, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGRX5551 == 18, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGRA4444 == 19, "Stable engine format value");
static_assert(IMAGE_FORMAT_DXT1_ONEBITALPHA == 20, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGRA5551 == 21, "Stable engine format value");
static_assert(IMAGE_FORMAT_UV88 == 22, "Stable engine format value");
static_assert(IMAGE_FORMAT_UVWQ8888 == 23, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGBA16161616F == 24, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGBA16161616 == 25, "Stable engine format value");
static_assert(IMAGE_FORMAT_UVLX8888 == 26, "Stable engine format value");
static_assert(IMAGE_FORMAT_R32F == 27, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGB323232F == 28, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGBA32323232F == 29, "Stable engine format value");
static_assert(IMAGE_FORMAT_RG1616F == 30, "Stable engine format value");
static_assert(IMAGE_FORMAT_RG3232F == 31, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGBX8888 == 32, "Stable engine format value");
static_assert(IMAGE_FORMAT_NULL == 33, "Stable engine format value");
static_assert(IMAGE_FORMAT_ATI2N == 34, "Stable engine format value");
static_assert(IMAGE_FORMAT_ATI1N == 35, "Stable engine format value");
static_assert(IMAGE_FORMAT_RGBA1010102 == 36, "Stable engine format value");
static_assert(IMAGE_FORMAT_BGRA1010102 == 37, "Stable engine format value");
static_assert(IMAGE_FORMAT_R16F == 38, "Stable engine format value");
static_assert(IMAGE_FORMAT_D16 == 39, "Stable engine format value");
static_assert(IMAGE_FORMAT_D15S1 == 40, "Stable engine format value");
static_assert(IMAGE_FORMAT_D32 == 41, "Stable engine format value");
static_assert(IMAGE_FORMAT_D24S8 == 42, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_D24S8 == 43, "Stable engine format value");
static_assert(IMAGE_FORMAT_D24X8 == 44, "Stable engine format value");
static_assert(IMAGE_FORMAT_D24X4S4 == 45, "Stable engine format value");
static_assert(IMAGE_FORMAT_D24FS8 == 46, "Stable engine format value");
static_assert(IMAGE_FORMAT_D16_SHADOW == 47, "Stable engine format value");
static_assert(IMAGE_FORMAT_D24X8_SHADOW == 48, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_BGRX8888 == 49, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_RGBA8888 == 50, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_ABGR8888 == 51, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_ARGB8888 == 52, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_BGRA8888 == 53, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_RGB888 == 54, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_BGR888 == 55, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_BGRX5551 == 56, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_I8 == 57, "Stable engine format value");
static_assert(IMAGE_FORMAT_LINEAR_RGBA16161616 == 58, "Stable engine format value");
static_assert(IMAGE_FORMAT_LE_BGRX8888 == 59, "Stable engine format value");
static_assert(IMAGE_FORMAT_LE_BGRA8888 == 60, "Stable engine format value");
static_assert(NUM_IMAGE_FORMATS == 61, "Stable format count");

int main(int argc,char **argv)
{
    if(argc<2 || argc>3)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    FILE *table=argc==3?fopen(argv[2],"w"):nullptr;
    if(argc==3 && !table)return 4;
    for(int format=-1;format<NUM_IMAGE_FORMATS;++format)
    {
        const ImageFormatInfo_t &info=ImageLoader::ImageFormatInfo(ImageFormat(format));
        if(!info.m_pName || strlen(info.m_pName)>=64)return 5;
        int values[11]={format,info.m_nNumBytes,info.m_nNumRedBits,info.m_nNumGreenBits,
            info.m_nNumBlueBits,info.m_nNumAlphaBits,info.m_nNumDepthBits,info.m_nNumStencilBits,
            info.m_bIsCompressed,info.m_bIsFloat,info.m_bIsDepthFormat};
        char name[64]={};strcpy(name,info.m_pName);
        if(fwrite(values,sizeof(values),1,out)!=1 || fwrite(name,sizeof(name),1,out)!=1)return 6;
        if(table) {
            fprintf(table,"%d\t%s",format,name);
            for(int i=1;i<11;++i)fprintf(table,"\t%d",values[i]);
            fputc('\n',table);
        }
        if(&info!=&ImageLoader::ImageFormatInfo(ImageFormat(format)))return 7;
    }
    const ImageFormatInfo_t &rgba=ImageLoader::ImageFormatInfo(IMAGE_FORMAT_RGBA8888);
    const ImageFormatInfo_t &rgb=ImageLoader::ImageFormatInfo(IMAGE_FORMAT_RGB888);
    const ImageFormatInfo_t &bc=ImageLoader::ImageFormatInfo(IMAGE_FORMAT_DXT1);
    if(rgba.m_nNumBytes!=4 || rgba.m_nNumAlphaBits!=8 || rgb.m_nNumBytes!=3 || rgb.m_nNumAlphaBits!=0 || !bc.m_bIsCompressed)return 8;
#ifdef BITMAP_SOURCE_TEST
    const auto &unknown = ImageLoader::ImageFormatInfo(IMAGE_FORMAT_UNKNOWN);
    if (&ImageLoader::ImageFormatInfo(IMAGE_FORMAT_DEFAULT) != &unknown ||
        &ImageLoader::ImageFormatInfo(ImageFormat(NUM_IMAGE_FORMATS)) != &unknown) return 11;
#endif
    if(fclose(out))return 9;
    if(table && fclose(table))return 10;
    printf("Bitmap metadata: %d formats; layout, stable-reference and known-format checks passed.\n",NUM_IMAGE_FORMATS+1);
}
