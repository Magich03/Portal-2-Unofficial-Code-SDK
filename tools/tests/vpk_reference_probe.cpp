// Characterize the archived VPK implementation using only a temporary directory.
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "vpklib/packedstore.h"
#include "tier1/utlbuffer.h"
#include <windows.h>
#undef GetCurrentDirectory

// The archive uses both this tier2 service and its explicit constructor argument.
IFileSystem *g_pFullFileSystem = NULL;

class ProbeFileSystem : public IFileSystem
{
public:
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
    int Read(void *p, int n, FileHandle_t f) override { return (int)fread(p,1,n,(FILE*)f); }
    int Write(const void *p, int n, FileHandle_t f) override { return (int)fwrite(p,1,n,(FILE*)f); }
    FileHandle_t Open(const char *p, const char *m, const char *) override { return fopen(p,m); }
    void Close(FileHandle_t f) override { fclose((FILE*)f); }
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

static void DumpRead(CPackedStore &store, const char *name)
{
    CPackedStoreFileHandle f=store.OpenFile(name);
    printf("open\t%s\t%d",name,(bool)f);
    if(f)
    {
        printf("\t%d\t%d\t%d",f.m_nFileSize,f.m_nMetaDataSize,f.m_nFileNumber);
        unsigned char bytes[128];int n=f.Read(bytes,sizeof(bytes));printf("\t%d\t",n);
        for(int i=0;i<n;++i)printf("%02x",bytes[i]);
        printf("\t%d\t%d",f.Tell(),f.Read(bytes,1));
    }
    puts("");fflush(stdout);
}

static void DumpLists(CPackedStore &store)
{
    const char *patterns[]={NULL,"*","*.txt","folder/*","folder/a*.txt","missing/*",
        "folder/s*","folder/sub/*","folder/b*.txt"};
    for(int i=0;i<ARRAYSIZE(patterns);++i)
    {
        CUtlStringList files,dirs;
        int count=patterns[i]?store.GetFileList(patterns[i],files,false,true):store.GetFileList(files,false,true);
        printf("list\t%d\t%d",i,count);
        FOR_EACH_VEC(files,j)printf("\t%s",files[j]);
        puts("");files.PurgeAndDeleteElements();
        count=patterns[i]?store.GetFileAndDirLists(patterns[i],dirs,files,true):store.GetFileAndDirLists(dirs,files,true);
        printf("dirs\t%d\t%d",i,count);
        FOR_EACH_VEC(dirs,j)printf("\tD:%s",dirs[j]);
        FOR_EACH_VEC(files,j)printf("\tF:%s",files[j]);
        puts("");files.PurgeAndDeleteElements();dirs.PurgeAndDeleteElements();fflush(stdout);
    }
}

int main(int argc,char **argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);
    if(argc!=2 && argc!=3)return 2;
    bool multi=argc==3;
    ProbeFileSystem fs;
    g_pFullFileSystem=&fs;
    if(argc==3 && !strcmp(argv[2],"inspect"))
    {
        CPackedStore store(argv[1],&fs,false);
        printf("empty\t%d\n",store.IsEmpty());
        DumpRead(store,"probe.txt");
        return 0;
    }
    if(argc==3 && !strcmp(argv[2],"mutation"))
    {
        {
            CPackedStore store(argv[1],&fs,true);
            char data[]="xy";
            printf("seed\t%d\n",store.AddFile("folder/alpha.txt",1,2,data,2,false));
            puts("before");DumpLists(store);
            printf("sibling\t%d\n",store.AddFile("folder/beta.txt",1,2,data,2,false));
            printf("nested\t%d\n",store.AddFile("folder/sub/child.txt",1,2,data,2,false));
            puts("after");DumpLists(store);
            store.Write();
            puts("after-write");DumpLists(store);
        }
        CPackedStore reopened(argv[1],&fs,false);
        puts("after-reopen");DumpLists(reopened);
        return 0;
    }
    {
        CPackedStore store(argv[1],&fs,true);
        store.SetWriteChunkSize(32);
        printf("empty\t%d\n",store.IsEmpty());fflush(stdout);
        char data[]="metadata-and-body";
        printf("add\t%d\n",store.AddFile("folder/alpha.txt",1,4,data,sizeof(data)-1,multi));fflush(stdout);
        printf("same\t%d\n",store.AddFile("folder/alpha.txt",1,4,data,sizeof(data)-1,multi));fflush(stdout);
        char replacement[]="replacement-payload-with-new-content";
        printf("update\t%d\n",store.AddFile("folder/alpha.txt",1,3,replacement,sizeof(replacement)-1,multi));fflush(stdout);
        char preload[]="preload-only";
        printf("preload\t%d\n",store.AddFile("root.dat",1,sizeof(preload)-1,preload,sizeof(preload)-1,multi));fflush(stdout);
        const char *extraNames[]={"folder/sub/child.txt","folder/beta.txt","folder/sub.deep/leaf.bin"};
        char extra[]="xy";
        for(int i=0;i<ARRAYSIZE(extraNames);++i)
            printf("extra\t%d\t%d\n",i,store.AddFile(extraNames[i],1,2,extra,2,multi));
        char multipart[]="part-body";
        printf("multipart\t%d\n",store.AddFile("folder/multipart.bin",2,2,multipart,sizeof(multipart)-1,multi));
        store.Write();puts("written");fflush(stdout);
    }
    {
        CPackedStore store(argv[1],&fs,true);
        store.SetWriteChunkSize(32);
        char replacement[]="replacement-payload-with-new-content";
        printf("repack\t%d\n",store.AddFile("folder/alpha.txt",1,5,replacement,sizeof(replacement)-1,multi));
        char later[]="later";
        printf("append\t%d\n",store.AddFile("later.dat",1,1,later,sizeof(later)-1,multi));
        store.Write();puts("rewritten");fflush(stdout);
    }
    {
        CPackedStore store(argv[1],&fs,false);
        printf("reopened\t%d\n",store.IsEmpty());fflush(stdout);
        DumpRead(store,"folder/alpha.txt");
        DumpRead(store,"FOLDER/ALPHA.TXT");
        DumpRead(store,"root.dat");
        DumpRead(store,"missing.txt");
        DumpRead(store,"folder/multipart.bin");
        DumpRead(store,"later.dat");
        DumpLists(store);
    }
    return 0;
}
