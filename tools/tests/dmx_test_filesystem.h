#pragma once
#include <direct.h>
class DmxFileSystem : public IFileSystem
{
public:
    int opens=0, closes=0; bool shortRead=false, shortWrite=false, badFlush=false, hugeSize=false; const char *expectedID=nullptr;
    void CheckID(const char *id) { if ((id==nullptr)!=(expectedID==nullptr) || (id && strcmp(id,expectedID))) abort(); }
    bool Connect(CreateInterfaceFn) override { abort(); }
    void Disconnect() override { abort(); }
    void *QueryInterface(const char *) override { abort(); }
    InitReturnVal_t Init() override { abort(); }
    void Shutdown() override { abort(); }
    const AppSystemInfo_t *GetDependencies() override { abort(); }
    AppSystemTier_t GetTier() override { abort(); }
    void Reconnect(CreateInterfaceFn,const char *) override { abort(); }
    bool IsOk(FileHandle_t f) override { return f && !badFlush && !ferror((FILE*)f); }
    char *ReadLine(char *p,int n,FileHandle_t f) override { return fgets(p,n,(FILE*)f); }
    void RemoveFile(const char *p,const char *) override { remove(p); }
    void CreateDirHierarchy(const char *,const char *) override { abort(); }
#define DMX_TEST_CURRENT_DIRECTORY
#define BITMAP_TEST_OPENEX
#include "vpk_unused_filesystem_methods.inc"
#undef BITMAP_TEST_OPENEX
#undef DMX_TEST_CURRENT_DIRECTORY
    bool GetCurrentDirectory(char *p,int n) override { return _getcwd(p,n)!=nullptr; }
    FileHandle_t OpenEx(const char *p,const char *m,unsigned flags,const char *id,char **resolved) override {
        if(resolved)abort();
        if(flags)abort();
        return Open(p,m,id);
    }
    int Read(void *p, int n, FileHandle_t f) override { return (int)fread(p,1,shortRead && n>0?n-1:n,(FILE*)f); }
    int Write(const void *p, int n, FileHandle_t f) override { return (int)fwrite(p,1,shortWrite && n>0?n-1:n,(FILE*)f); }
    FileHandle_t Open(const char *p, const char *m, const char *id) override { CheckID(id); FILE *f=fopen(p,m);if(f)++opens;return f; }
    void Close(FileHandle_t f) override { ++closes;fclose((FILE*)f); }
    void Seek(FileHandle_t f, int p, FileSystemSeek_t t) override
    { fseek((FILE*)f,p,t==FILESYSTEM_SEEK_HEAD?SEEK_SET:t==FILESYSTEM_SEEK_CURRENT?SEEK_CUR:SEEK_END); }
    unsigned Tell(FileHandle_t f) override { return (unsigned)ftell((FILE*)f); }
    unsigned Size(FileHandle_t f) override
    { if(hugeSize)return 0xffffffffu;long p=ftell((FILE*)f);fseek((FILE*)f,0,SEEK_END);long n=ftell((FILE*)f);fseek((FILE*)f,p,SEEK_SET);return (unsigned)n; }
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

