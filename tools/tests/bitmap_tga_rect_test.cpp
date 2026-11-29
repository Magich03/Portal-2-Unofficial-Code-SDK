#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include "bitmap/tgawriter.h"
#ifdef BITMAP_SOURCE_TEST
IFileSystem *g_pFullFileSystem=nullptr;
#endif
class BitmapFileSystem : public IFileSystem
{
public:
    int opens=0, closes=0; bool shortRead=false; bool shortWrite=false; bool failOpen=false;
    bool Connect(CreateInterfaceFn) override { abort(); }
    void Disconnect() override { abort(); }
    void *QueryInterface(const char *) override { abort(); }
    InitReturnVal_t Init() override { abort(); }
    void Shutdown() override { abort(); }
    const AppSystemInfo_t *GetDependencies() override { abort(); }
    AppSystemTier_t GetTier() override { abort(); }
    void Reconnect(CreateInterfaceFn,const char *) override { abort(); }
    bool IsOk(FileHandle_t f) override { return f && !ferror((FILE*)f); }
    char *ReadLine(char *p,int n,FileHandle_t f) override { return fgets(p,n,(FILE*)f); }
    void RemoveFile(const char *p,const char *) override { remove(p); }
    void CreateDirHierarchy(const char *,const char *) override { abort(); }
#include "vpk_unused_filesystem_methods.inc"
    int Read(void *p, int n, FileHandle_t f) override { return (int)fread(p,1,shortRead && n>0?n-1:n,(FILE*)f); }
    int Write(const void *p, int n, FileHandle_t f) override { return (int)fwrite(p,1,shortWrite && n>0?n-1:n,(FILE*)f); }
    FileHandle_t Open(const char *p, const char *m, const char *) override { if(failOpen)return nullptr;FILE *f=fopen(p,m);if(f)++opens;return f; }
    void Close(FileHandle_t f) override { ++closes;fclose((FILE*)f); }
    void Seek(FileHandle_t f, int p, FileSystemSeek_t t) override
    { fseek((FILE*)f,p,t==FILESYSTEM_SEEK_HEAD?SEEK_SET:t==FILESYSTEM_SEEK_CURRENT?SEEK_CUR:SEEK_END); }
    unsigned Tell(FileHandle_t f) override { return (unsigned)ftell((FILE*)f); }
    unsigned Size(FileHandle_t f) override
    { long p=ftell((FILE*)f);fseek((FILE*)f,0,SEEK_END);long n=ftell((FILE*)f);fseek((FILE*)f,p,SEEK_SET);return (unsigned)n; }
    unsigned Size(const char *p, const char *) override
    { FILE *f=fopen(p,"rb");if(!f)return 0;unsigned n=Size(f);fclose(f);return n; }
    void Flush(FileHandle_t f) override { fflush((FILE*)f); }
    bool Precache(const char *p, const char *id) override { return FileExists(p,id); }
    bool FileExists(const char *p, const char *) override { struct _stat s;return _stat(p,&s)==0; }
    bool IsFileWritable(const char *p, const char *) override
    { struct _stat s;return _stat(p,&s)==0 && (s.st_mode&_S_IWRITE)!=0; }
    bool SetFileWritable(const char *, bool, const char *) override { abort(); }
    long GetFileTime(const char *p, const char *) override
    { struct _stat s;return _stat(p,&s)==0?(long)s.st_mtime:0; }
    bool ReadFile(const char *p,const char *,CUtlBuffer &b,int limit,int offset,FSAllocFunc_t alloc) override
    { if(alloc)abort();FILE *f=fopen(p,"rb");if(!f)return false;int n=(int)Size(f)-offset;if(limit>0&&n>limit)n=limit;
      if(n<0){fclose(f);return false;}fseek(f,offset,SEEK_SET);unsigned char data[4096];
      while(n>0){int r=(int)fread(data,1,n>4096?4096:n,f);if(!r){fclose(f);return false;}b.Put(data,r);n-=r;}fclose(f);return true; }
    bool WriteFile(const char *p,const char *,CUtlBuffer &b) override
    { FILE *f=fopen(p,"wb");if(!f)return false;bool ok=fwrite(b.Base(),1,b.TellPut(),f)==(size_t)b.TellPut();fclose(f);return ok; }
    bool UnzipFile(const char *,const char *,const char *) override { abort(); }
};

int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 BitmapFileSystem host;g_pFullFileSystem=&host;std::string name=std::string(argv[1])+".tga";
 const ImageFormat formats[]={IMAGE_FORMAT_BGR888,IMAGE_FORMAT_I8,IMAGE_FORMAT_BGRA8888};
 const int widths[]={1,2,7,16},heights[]={1,3,8};int count=0;
 for(auto format:formats)for(int w:widths)for(int h:heights)for(int shape=0;shape<3;++shape)for(int mode=0;mode<3;++mode){
  int before=host.opens;int ok=TGAWriter::WriteDummyFileNoAlloc(name.c_str(),w,h,format);
  if(!ok || host.opens!=before+1 || host.closes!=host.opens)return 4;
  unsigned char source[8192],saved[8192];for(int i=0;i<8192;++i)source[i]=static_cast<unsigned char>(i*31+7);memcpy(saved,source,sizeof(source));
  int x=shape==0?0:w/2,y=shape==0?0:h/2,rw=shape==2?0:w-x,rh=shape==2?0:h-y;
  int bytes=ImageLoader::SizeInBytes(format),stride=mode==0?rw:mode==1?rw+3:-(rw+3);
  auto *pixels=source+16+(mode==2 && rh>0?(rh-1)*(-stride)*bytes:0);
  ok=TGAWriter::WriteRectNoAlloc(pixels,name.c_str(),x,y,rw,rh,stride,format);
  if(!ok || host.closes!=host.opens || memcmp(source,saved,sizeof(source)))return 5;
  FILE *f=fopen(name.c_str(),"rb");if(!f)return 6;unsigned char record[8192]={};int length=(int)fread(record,1,sizeof(record),f);fclose(f);remove(name.c_str());
  if(length!=18+w*h*bytes || record[12]!=w || record[14]!=h || record[16]!=bytes*8 || record[17]!=32)return 7;
  for(int py=0;py<h;++py)for(int px=0;px<w;++px)for(int c=0;c<bytes;++c){
   unsigned char expected=px>=x && px<x+rw && py>=y && py<y+rh?pixels[((py-y)*stride+px-x)*bytes+c]:0;
   if(record[18+(py*w+px)*bytes+c]!=expected)return 8;
  }
  if(fwrite(&ok,4,1,out)!=1 || fwrite(&length,4,1,out)!=1 || fwrite(record,1,sizeof(record),out)!=sizeof(record))return 9;++count;
 }
#ifdef BITMAP_SOURCE_TEST
 unsigned char pixel[4]={};
 host.shortWrite=true;if(TGAWriter::WriteDummyFileNoAlloc(name.c_str(),1,1,IMAGE_FORMAT_BGRA8888))return 10;
 host.shortWrite=false;if(!TGAWriter::WriteDummyFileNoAlloc(name.c_str(),1,1,IMAGE_FORMAT_BGRA8888))return 11;
 host.shortRead=true;if(TGAWriter::WriteRectNoAlloc(pixel,name.c_str(),0,0,1,1,1,IMAGE_FORMAT_BGRA8888))return 12;
 host.shortRead=false;
 if(TGAWriter::WriteRectNoAlloc(pixel,name.c_str(),1,0,1,1,1,IMAGE_FORMAT_BGRA8888))return 13;
 if(TGAWriter::WriteRectNoAlloc(pixel,name.c_str(),0,0,1,1,1,IMAGE_FORMAT_BGR888))return 14;
 host.shortWrite=true;if(TGAWriter::WriteRectNoAlloc(pixel,name.c_str(),0,0,1,1,1,IMAGE_FORMAT_BGRA8888))return 15;
 host.shortWrite=false;host.failOpen=true;
 if(TGAWriter::WriteDummyFileNoAlloc(name.c_str(),1,1,IMAGE_FORMAT_BGRA8888) || TGAWriter::WriteRectNoAlloc(pixel,name.c_str(),0,0,1,1,1,IMAGE_FORMAT_BGRA8888))return 16;
 if(host.opens!=host.closes)return 17;remove(name.c_str());
#endif
 if(fclose(out))return 18;printf("TGA no-allocation writer: %d exact cases; pixel stride, untouched areas, signed strides and handles passed.\n",count);
}
