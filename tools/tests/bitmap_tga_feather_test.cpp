#include <windows.h>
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
 const int sizes[]={4,9,16};int count=0;
 for(auto format:formats)for(int size:sizes)for(int guard=0;guard<3;++guard)for(int location=0;location<3;++location)for(int mode=0;mode<2;++mode)for(int pass=0;pass<2;++pass){
  int bytes=ImageLoader::SizeInBytes(format),w=size/2,h=size/2,gw=guard,gh=guard==2?1:guard;
  int x=location==0?0:location==1?size/3:size-1,y=x;
  int stride=w+2*gw+3;if(mode)stride=-stride;
  unsigned char source[8192],saved[8192];for(int i=0;i<8192;++i)source[i]=static_cast<unsigned char>(i*31+7);memcpy(saved,source,sizeof(source));
  auto *pixels=source+16+(mode?(h+2*gh-1)*(-stride)*bytes:0);
  if(!TGAWriter::WriteDummyFileNoAlloc(name.c_str(),size,size,format))return 4;
  int ok=0;
  for(int n=0;n<=pass;++n)ok=TGAWriter::WriteRectNoAllocFeather(pixels,name.c_str(),x,y,w,h,gw,gh,stride,format);
  if(!ok || host.opens!=host.closes || memcmp(source,saved,sizeof(source)))return 5;
  FILE *f=fopen(name.c_str(),"rb");if(!f)return 6;unsigned char record[8192]={};int length=(int)fread(record,1,sizeof(record),f);fclose(f);remove(name.c_str());
  if(length!=18+size*size*bytes)return 7;
  if(fwrite(&ok,4,1,out)!=1 || fwrite(&length,4,1,out)!=1 || fwrite(record,1,sizeof(record),out)!=sizeof(record))return 8;++count;
 }
#ifdef BITMAP_SOURCE_TEST
 unsigned char source[256]={};if(!TGAWriter::WriteDummyFileNoAlloc(name.c_str(),4,4,IMAGE_FORMAT_BGR888))return 9;
 host.shortRead=true;if(TGAWriter::WriteRectNoAllocFeather(source,name.c_str(),0,0,2,2,1,1,4,IMAGE_FORMAT_BGR888))return 10;
 host.shortRead=false;host.shortWrite=true;if(TGAWriter::WriteRectNoAllocFeather(source,name.c_str(),0,0,2,2,1,1,4,IMAGE_FORMAT_BGR888))return 11;
 host.shortWrite=false;if(host.opens!=host.closes)return 12;remove(name.c_str());
 SYSTEM_INFO sys;GetSystemInfo(&sys);
 auto *memory=static_cast<unsigned char*>(VirtualAlloc(nullptr,sys.dwPageSize*2,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
 if(!memory)return 14;DWORD oldProtection;
 if(!VirtualProtect(memory+sys.dwPageSize,sys.dwPageSize,PAGE_NOACCESS,&oldProtection))return 15;
 auto *last=memory+sys.dwPageSize-1;*last=17;
 if(!TGAWriter::WriteDummyFileNoAlloc(name.c_str(),3,3,IMAGE_FORMAT_I8) ||
    !TGAWriter::WriteRectNoAllocFeather(last,name.c_str(),1,1,1,1,0,0,1,IMAGE_FORMAT_I8))return 16;
 VirtualFree(memory,0,MEM_RELEASE);remove(name.c_str());
#endif
 if(fclose(out))return 13;printf("Feather writer: %d cases, clipping, guard bands, reverse strides and accumulation.\n",count);
}
