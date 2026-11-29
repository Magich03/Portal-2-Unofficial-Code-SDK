#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include "bitmap/psd.h"
#ifdef BITMAP_SOURCE_TEST
#include "bitmap/bitmap.h"
static_assert(sizeof(Bitmap_t)==28,"Native bitmap layout");
#else
#include "legacy_bitmap/bitmap.h"
static_assert(sizeof(Bitmap_t)==16,"Legacy oracle layout");
#endif
#ifdef BITMAP_SOURCE_TEST
IFileSystem *g_pFullFileSystem=nullptr;
#endif
class BitmapFileSystem : public IFileSystem
{
public:
    int opens=0, closes=0; bool shortRead=false; const char *expectedID=nullptr;
    void CheckID(const char *id) { if ((id==nullptr)!=(expectedID==nullptr) || (id && strcmp(id,expectedID))) abort(); }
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
#define BITMAP_TEST_OPENEX
#include "vpk_unused_filesystem_methods.inc"
#undef BITMAP_TEST_OPENEX
    FileHandle_t OpenEx(const char *p,const char *m,unsigned flags,const char *id,char **resolved) override {
        if(resolved)abort();
        static bool first=true;if(first){fprintf(stderr,"PSD oracle OpenEx flags=%u\n",flags);first=false;}
        return Open(p,m,id);
    }
    int Read(void *p, int n, FileHandle_t f) override { return (int)fread(p,1,shortRead && n>0?n-1:n,(FILE*)f); }
    int Write(const void *p, int n, FileHandle_t f) override { return (int)fwrite(p,1,n,(FILE*)f); }
    FileHandle_t Open(const char *p, const char *m, const char *id) override { CheckID(id); FILE *f=fopen(p,m);if(f)++opens;return f; }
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
    bool ReadFile(const char *p,const char *id,CUtlBuffer &b,int limit,int offset,FSAllocFunc_t alloc) override
    { CheckID(id); if(alloc)abort();FILE *f=fopen(p,"rb");if(!f)return false;int n=(int)Size(f)-offset;if(limit>0&&n>limit)n=limit;
      if(n<0){fclose(f);return false;}fseek(f,offset,SEEK_SET);unsigned char data[4096];
      while(n>0){int r=(int)fread(data,1,n>4096?4096:n,f);if(!r){fclose(f);return false;}b.Put(data,r);n-=r;}fclose(f);return true; }
    bool WriteFile(const char *p,const char *,CUtlBuffer &b) override
    { FILE *f=fopen(p,"wb");if(!f)return false;bool ok=fwrite(b.Base(),1,b.TellPut(),f)==(size_t)b.TellPut();fclose(f);return ok; }
    bool UnzipFile(const char *,const char *,const char *) override { abort(); }
};

static void BE32(unsigned char *p,unsigned v) { for(int i=0;i<4;++i)p[i]=(unsigned char)(v>>(24-i*8)); }
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 std::string name=std::string(argv[1])+".psd";BitmapFileSystem host;g_pFullFileSystem=&host;
 const int widths[]={1,2,4,8},heights[]={1,2,4};
 for(int mode=0;mode<3;++mode)for(int w:widths)for(int h:heights)for(int path=0;path<2;++path)for(int failure=0;failure<3;++failure) {
  unsigned char header[40]={ '8','B','P','S',0,1 };
  const int channels=mode==0?1:mode==1?3:4;
  header[13]=channels;header[23]=8;header[25]=mode==0?1:3;BE32(header+14,h);BE32(header+18,w);
  if(failure==2)header[0]='9';
  FILE *file=fopen(name.c_str(),"wb");if(!file)return 4;fwrite(header,sizeof(header),1,file);
  for(int i=0;i<w*h*channels;++i)fputc((i*31+w*7)&255,file);fclose(file);
  host.expectedID=path?"GAME":nullptr;
  const char *input=failure==1?"this-bitmap-test-file-does-not-exist.psd":name.c_str();
  int width=-7,height=-9;ImageFormat format=IMAGE_FORMAT_UNKNOWN;float gamma=-1;
  int identified=IsPSDFile(input,host.expectedID);
  int info=PSDGetInfo(input,host.expectedID,&width,&height,&format,&gamma);
  Bitmap_t image;int loaded=PSDReadFileRGBA8888(input,host.expectedID,image);
  if(identified!=(failure==0)||info!=identified||loaded!=identified)return 5;
  if(host.opens!=host.closes)return 6;
  unsigned char decoded[1024]={};
#ifdef BITMAP_SOURCE_TEST
  const unsigned char *bits=image.GetBits();
#else
  const unsigned char *bits=image.m_pBits;
#endif
  if(loaded) {
   memcpy(decoded,bits,w*h*4);
   for(int i=0;i<w*h;++i)for(int c=0;c<4;++c) {
    int expected=c==3 && channels<4?255:(((mode==0?i:c*w*h+i)*31+w*7)&255);
    if(decoded[i*4+c]!=expected)return 7;
   }
  }
  int record[7]={identified,info,width,height,format,0,loaded};memcpy(record+5,&gamma,4);
  if(fwrite(record,sizeof(record),1,out)!=1||fwrite(decoded,sizeof(decoded),1,out)!=1)return 8;
 }
#ifdef BITMAP_SOURCE_TEST
 FILE *valid=fopen(name.c_str(),"r+b");if(!valid)return 13;fputc('8',valid);fclose(valid);
 host.expectedID=nullptr;host.shortRead=false;
 Bitmap_t check;if(!PSDReadFileRGBA8888(name.c_str(),nullptr,check))return 14;
 host.shortRead=true;
 Bitmap_t retained;retained.Init(1,1,IMAGE_FORMAT_RGBA8888);auto *before=retained.GetBits();
 int w=-7,h=-9;ImageFormat fmt=IMAGE_FORMAT_UNKNOWN;float gamma=-1;
 if(IsPSDFile(name.c_str(),nullptr)||PSDGetInfo(name.c_str(),nullptr,&w,&h,&fmt,&gamma)||
    PSDReadFileRGBA8888(name.c_str(),nullptr,retained)||retained.GetBits()!=before||host.opens!=host.closes)return 9;
 if(w!=-7||h!=-9||fmt!=IMAGE_FORMAT_UNKNOWN||gamma!=-1)return 10;
 g_pFullFileSystem=nullptr;
 if(IsPSDFile(name.c_str(),nullptr)||PSDGetInfo(name.c_str(),nullptr,&w,&h,&fmt,&gamma)||PSDReadFileRGBA8888(name.c_str(),nullptr,retained))return 11;
#endif
 if(remove(name.c_str())||fclose(out))return 12;
 puts("PSD filenames: 216 exact cases, mounted path IDs, pixels, missing/invalid files; source short-read cleanup and absent service passed.");
}
