#include "bitmap/imageformat.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 const ImageFormat formats[]={IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT3,IMAGE_FORMAT_DXT5,IMAGE_FORMAT_ATI1N,IMAGE_FORMAT_ATI2N,IMAGE_FORMAT_DXT1_ONEBITALPHA};
 const int dims[][2]={{1,1},{2,3},{3,2},{4,4},{8,4},{4,8},{8,12},{12,8}};
 for(auto f:formats)for(auto &dim:dims)for(int mode=0;mode<4;++mode)for(int alias=0;alias<2;++alias){
 unsigned char src[1024],dst[1024],expected[1024];
 for(int i=0;i<1024;++i)src[i]=static_cast<unsigned char>(i*37+11);
 memset(dst,0xA7,sizeof(dst));if(alias)memcpy(dst,src,sizeof(dst));memcpy(expected,dst,sizeof(dst));
 int w=dim[0],h=dim[1];int bytes=f==IMAGE_FORMAT_DXT1_ONEBITALPHA?0:((w+3)/4)*((h+3)/4)*(f==IMAGE_FORMAT_DXT1 || f==IMAGE_FORMAT_ATI1N?8:16);
 memcpy(expected+17,src+17,bytes);
 std::uint32_t ok=ImageLoader::ConvertImageFormat(alias?dst+17:src+17,f,dst+17,f,w,h,mode&1?123:0,mode&2?117:0);
 if(!ok || memcmp(dst,expected,sizeof(dst)))return 4;
 for(int i=0;i<1024;++i)if(src[i]!=static_cast<unsigned char>(i*37+11))return 5;
 if(fwrite(&ok,4,1,out)!=1 || fwrite(dst,sizeof(dst),1,out)!=1)return 6;
 }
 const ImageFormat decodeFormats[]={IMAGE_FORMAT_DXT1,IMAGE_FORMAT_DXT5,IMAGE_FORMAT_ATI1N,IMAGE_FORMAT_ATI2N};
 for(auto f:decodeFormats)for(int mode=1;mode<4;++mode)for(int size=4;size<=8;size+=4){
 unsigned char src[1024]={},dst[1024];memset(dst,0xA7,sizeof(dst));
 std::uint32_t ok=ImageLoader::ConvertImageFormat(src,f,dst,IMAGE_FORMAT_BGRA8888,size,size,mode&1?7:0,mode&2?5:0);
 if(ok)return 7;for(auto v:dst)if(v!=0xA7)return 8;
 if(fwrite(&ok,4,1,out)!=1 || fwrite(dst,sizeof(dst),1,out)!=1)return 9;
 }
 if(fclose(out))return 10;
 puts("Compressed contract: 384 same-format copies (including alias and ignored strides), 24 nonzero-stride decode rejections; complete buffers checked.");
}
