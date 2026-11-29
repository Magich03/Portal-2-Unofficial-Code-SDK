#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include "bitmap/tgaloader.h"
#ifdef BITMAP_SOURCE_TEST
IFileSystem *g_pFullFileSystem=nullptr;
#endif
class BitmapFileSystem : public IFileSystem
{
public:
    int opens=0, closes=0; bool shortRead=false;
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
    int Write(const void *p, int n, FileHandle_t f) override { return (int)fwrite(p,1,n,(FILE*)f); }
    FileHandle_t Open(const char *p, const char *m, const char *) override { FILE *f=fopen(p,m);if(f)++opens;return f; }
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

int main(int argc,char **argv){
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 std::string name=std::string(argv[1])+".tga";BitmapFileSystem host;g_pFullFileSystem=&host;
 const int widths[]={1,2,4,8},heights[]={1,2,4};
 for(int mode=0;mode<3;++mode)for(int w:widths)for(int h:heights)for(int failure=0;failure<3;++failure){
 FILE *file=fopen(name.c_str(),"wb");if(!file)return 4;
 unsigned char header[18]={};header[2]=mode==0?3:2;header[12]=w;header[14]=h;header[16]=mode==0?8:mode==1?24:32;header[17]=32;
 fwrite(header,18,1,file);for(int i=0;i<w*h*(header[16]/8);++i)fputc((i*31+w*7)&255,file);fclose(file);
 host.shortRead=failure==1;const char *path=failure==2?"this-bitmap-test-file-does-not-exist.tga":name.c_str();
 int width=-7,height=-9;ImageFormat format=IMAGE_FORMAT_UNKNOWN;float gamma=-1;
 int ok=TGALoader::GetInfo(path,&width,&height,&format,&gamma);if(ok!=(failure==0))return 5;
 CUtlMemory<unsigned char> rgba;int rw=-7,rh=-9;int loaded=TGALoader::LoadRGBA8888(path,rgba,rw,rh);if(loaded!=(failure==0))return 6;
 unsigned char pixels[4096];memset(pixels,0xA7,sizeof(pixels));int mip=TGALoader::Load(pixels,path,w,h,IMAGE_FORMAT_RGBA8888,2.2f,true);if(mip!=(failure==0))return 7;
 if(host.opens!=host.closes)return 8;
 int record[9]={ok,width,height,format,0,loaded,rw,rh,mip};memcpy(record+4,&gamma,4);
 unsigned char decoded[1024]={};if(loaded)memcpy(decoded,rgba.Base(),w*h*4);
 if(fwrite(record,sizeof(record),1,out)!=1 || fwrite(decoded,sizeof(decoded),1,out)!=1 || fwrite(pixels,sizeof(pixels),1,out)!=1)return 9;
 }
 g_pFullFileSystem=nullptr;int w,h;ImageFormat format;float gamma;
 if(TGALoader::GetInfo(name.c_str(),&w,&h,&format,&gamma))return 10;
 if(remove(name.c_str()) || fclose(out))return 11;
 puts("TGA filesystem: 108 cases, header/RGBA/mip reads, missing files, short reads, balanced close and absent service passed.");
}
