// Storage operations for the Portal 2 v1 directory layout. Included after the
// packed directory helpers so private on-disk structures remain in one unit.
namespace
{
struct VpkHeader { uint32 marker, version, directorySize; };
using Bytes = std::vector<uint8>;
// VPK directory order is observable in unsorted enumeration. New names are
// prepended at each level; reading an existing directory preserves its order.
template<class Value> struct VpkNames : std::vector<std::pair<std::string,Value>>
{
    Value &FindOrAdd(const std::string &name,bool append)
    {
        for(auto &entry:*this)if(entry.first==name)return entry.second;
        if(append){this->push_back(std::make_pair(name,Value()));return this->back().second;}
        this->insert(this->begin(),std::make_pair(name,Value()));return this->front().second;
    }
    Value &operator[](const std::string &name){return FindOrAdd(name,false);}
    Value &Append(const std::string &name){return FindOrAdd(name,true);}
};
using FileTree = VpkNames<VpkNames<VpkNames<Bytes>>>;

bool ReadTree(const uint8 *data, size_t size, FileTree &tree)
{
    const uint8 *p=data, *end=data+size;
    auto string=[&](std::string &out) {
        const uint8 *start=p;
        while(p<end && *p)++p;
        if(p==end)return false;
        out.assign((const char*)start,(const char*)p++);return true;
    };
    std::string ext,dir,name;
    while(string(ext) && !ext.empty())
    {
        while(string(dir) && !dir.empty())
        {
            while(string(name) && !name.empty())
            {
                const uint8 *start=p;
                if(end-p<6)return false;
                uint16 preload;memcpy(&preload,p+4,2);p+=6;
                int partCount=0;
                for(;;)
                {
                    if(end-p<2)return false;
                    uint16 chunk;memcpy(&chunk,p,2);
                    if(chunk==0xffff){p+=2;break;}
                    if(end-p<10)return false;
                    uint32 offset,length;memcpy(&offset,p+2,4);memcpy(&length,p+6,4);
                    if(chunk>0x7fff || length>(uint32)(INT_MAX-preload) ||
                       offset>INT_MAX || length>(uint32)INT_MAX-offset)return false;
                    ++partCount;
                    p+=10;
                }
                if(!partCount || end-p<preload)return false;
                p+=preload;
                tree.Append(ext).Append(dir).Append(name)=Bytes(start,p);
            }
            if(p>=end)return false;
        }
        if(p>=end)return false;
    }
    return p==end && size && end[-1]==0;
}

Bytes WriteTree(const FileTree &tree)
{
    Bytes out;
    auto string=[&](const std::string &s){out.insert(out.end(),s.begin(),s.end());out.push_back(0);};
    for(const auto &ext:tree)
    {
        string(ext.first);
        for(const auto &dir:ext.second)
        {
            string(dir.first);
            for(const auto &file:dir.second)
            {string(file.first);out.insert(out.end(),file.second.begin(),file.second.end());}
            out.push_back(0);
        }
        out.push_back(0);
    }
    out.push_back(0);return out;
}
}

void CPackedStore::Init()
{
    m_pszFileBaseName[0]=m_pszFullPathName[0]=0;
    m_nWriteOffset=m_nChunkWriteIndex=0;
    m_nWriteChunkFileIndex=-1;
    m_nDirectoryDataSize=0;
    m_nWriteChunkSize=200*1024*1024;
    m_ChunkWriteHandle=NULL;m_pFileSystem=NULL;
    m_nHighestChunkFileIndex=-1;
    memset(m_pExtensionData,0,sizeof(m_pExtensionData));
    for(int i=0;i<ARRAYSIZE(m_FileHandles);++i)
    {m_FileHandles[i].m_nFileNumber=-1;m_FileHandles[i].m_hFileHandle=NULL;m_FileHandles[i].m_nCurOfs=0;}
    m_dirContents.SetLessFunc(DefLessFunc(int));
    m_DirectoryData.AddToTail(0);
}

CPackedStore::CPackedStore(const char *base,IBaseFileSystem *fs,bool openForWrite)
{
    Init();m_pFileSystem=fs;
    if(!base || !fs)return;
    V_strncpy(m_pszFileBaseName,base,sizeof(m_pszFileBaseName));
    int length=V_strlen(m_pszFileBaseName);
    if(length>=4 && !V_stricmp(m_pszFileBaseName+length-4,".vpk"))m_pszFileBaseName[length-=4]=0;
    if(length>=4 && !V_stricmp(m_pszFileBaseName+length-4,"_dir"))m_pszFileBaseName[length-4]=0;
    V_MakeAbsolutePath(m_pszFullPathName,sizeof(m_pszFullPathName),m_pszFileBaseName);
    V_strncat(m_pszFullPathName,".vpk",sizeof(m_pszFullPathName));
    char filename[MAX_PATH];GetDataFileName(filename,0x7fff);
    FileHandle_t file=fs->Open(filename,"rb");
    if(!file)
    {
        V_snprintf(filename,sizeof(filename),"%s.vpk",m_pszFileBaseName);
        file=fs->Open(filename,"rb");
    }
    if(file)
    {
        VpkHeader header={0,0,0};
        const unsigned size=fs->Size(file);
        int headerRead=fs->Read(&header,sizeof(header),file);
        bool versioned=headerRead>=4 && header.marker==0x55aa1234;
        bool supported=!versioned || (headerRead==sizeof(header) && header.version<=1);
        unsigned headerSize=versioned?sizeof(header):0;
        unsigned directorySize=versioned?header.directorySize:size;
        if(supported && size<=INT_MAX && size>=headerSize && directorySize>0 && directorySize<=size-headerSize)
        {
            fs->Seek(file,headerSize,FILESYSTEM_SEEK_HEAD);
            Bytes directory(directorySize);FileTree parsed;
            if(fs->Read(directory.data(),(int)directory.size(),file)==(int)directory.size() &&
               ReadTree(directory.data(),directory.size(),parsed))
            {
                m_DirectoryData.SetCount((int)directory.size());
                memcpy(m_DirectoryData.Base(),directory.data(),directory.size());
                m_nDirectoryDataSize=(int)directory.size();
                if(openForWrite && versioned)
                {
                    int remaining=(int)(size-headerSize-directorySize);
                    Bytes embedded(remaining);
                    if(!remaining || fs->Read(embedded.data(),remaining,file)==remaining)
                    {
                        m_EmbeddedChunkData.SetCount(remaining);
                        for(int i=0;i<remaining;++i)m_EmbeddedChunkData[i]=embedded[i];
                    }
                    else
                    {
                        // Do not retain a partially loaded directory for rewriting.
                        m_DirectoryData.SetCount(1);m_DirectoryData[0]=0;m_nDirectoryDataSize=0;
                    }
                }
            }
        }
        fs->Close(file);
    }
    BuildHashTables();
    m_nChunkWriteIndex=m_nHighestChunkFileIndex+1;
}

CPackedStore::~CPackedStore()
{
    CloseWriteHandle();
    for(int i=0;i<ARRAYSIZE(m_pExtensionData);++i)m_pExtensionData[i].Purge();
    for(int i=0;i<ARRAYSIZE(m_FileHandles);++i)
        if(m_FileHandles[i].m_nFileNumber!=-1 && m_FileHandles[i].m_hFileHandle)
            m_pFileSystem->Close(m_FileHandles[i].m_hFileHandle);
    m_directoryList.PurgeAndDeleteElements();
    FOR_EACH_MAP(m_dirContents,i){m_dirContents[i]->PurgeAndDeleteElements();delete m_dirContents[i];}
}

void CPackedStore::GetDataFileName(char *out,int index)
{
    if(index==0x7fff)V_snprintf(out,MAX_PATH,"%s_dir.vpk",m_pszFileBaseName);
    else V_snprintf(out,MAX_PATH,"%s_%03d.vpk",m_pszFileBaseName,index);
}

void CPackedStore::CloseWriteHandle()
{
    if(m_ChunkWriteHandle)m_pFileSystem->Close(m_ChunkWriteHandle);
    m_ChunkWriteHandle=NULL;m_nWriteChunkFileIndex=-1;
}

FileHandle_t CPackedStore::GetWriteHandle(int index)
{
    if(index!=m_nWriteChunkFileIndex || !m_ChunkWriteHandle)
    {
        CloseWriteHandle();char name[MAX_PATH];GetDataFileName(name,index);
        m_ChunkWriteHandle=m_pFileSystem->Open(name,"ab");
        if(m_ChunkWriteHandle){m_nWriteChunkFileIndex=index;m_nWriteOffset=m_pFileSystem->Size(m_ChunkWriteHandle);}
    }
    return m_ChunkWriteHandle;
}

FileHandleTracker_t &CPackedStore::GetFileHandle(int index)
{
    FileHandleTracker_t &tracker=m_FileHandles[index%ARRAYSIZE(m_FileHandles)];
    if(tracker.m_nFileNumber!=index)
    {
        if(tracker.m_nFileNumber!=-1 && tracker.m_hFileHandle)m_pFileSystem->Close(tracker.m_hFileHandle);
        char name[MAX_PATH];GetDataFileName(name,index);
        tracker.m_hFileHandle=m_pFileSystem->Open(name,"rb");
        if(!tracker.m_hFileHandle && index==0x7fff)
        {V_snprintf(name,sizeof(name),"%s.vpk",m_pszFileBaseName);tracker.m_hFileHandle=m_pFileSystem->Open(name,"rb");}
        tracker.m_nFileNumber=index;tracker.m_nCurOfs=0;
    }
    return tracker;
}

int CPackedStore::ReadData(CPackedStoreFileHandle &handle,void *out,int count)
{
    if(!out || count<=0 || handle.m_pOwner!=this)return 0;
    count=MIN(count,handle.m_nFileSize-handle.m_nCurrentFileOffset);
    int total=0;
    int preload=MIN(count,(int)handle.m_nMetaDataSize-handle.m_nCurrentFileOffset);
    if(preload>0)
    {memcpy(out,(const uint8*)handle.m_pMetaData+handle.m_nCurrentFileOffset,preload);
     total+=preload;count-=preload;handle.m_nCurrentFileOffset+=preload;}
    if(count>0)
    {
        FileHandleTracker_t &tracker=GetFileHandle(handle.m_nFileNumber);
        if(!tracker.m_hFileHandle)return total;
        tracker.m_Mutex.Lock();
        int offset=handle.m_nFileOffset+handle.m_nCurrentFileOffset-handle.m_nMetaDataSize;
        if(handle.m_nFileNumber==0x7fff)offset+=m_nDirectoryDataSize+sizeof(VpkHeader);
        m_pFileSystem->Seek(tracker.m_hFileHandle,offset,FILESYSTEM_SEEK_HEAD);
        int got=m_pFileSystem->Read((uint8*)out+total,count,tracker.m_hFileHandle);
        if(got>0){total+=got;handle.m_nCurrentFileOffset+=got;tracker.m_nCurOfs=offset+got;}
        tracker.m_Mutex.Unlock();
    }
    return total;
}

ePackedStoreAddResultCode CPackedStore::AddFile(const char *name,int parts,uint16 preload,
    void *data,uint32 size,bool multi,const uint32 *suppliedCRC)
{
    if(!name || !data || parts<1 || parts>(INT_MAX-8-preload)/10 ||
       preload>size || size>INT_MAX || !m_pFileSystem)return EPADD_ERROR;
    char dir[MAX_PATH],base[MAX_PATH],ext[MAX_PATH];SplitFileComponents(name,dir,base,ext);
    uint32 crc=suppliedCRC?*suppliedCRC:CRC32_ProcessSingleBuffer(data,size);
    CFileHeaderFixedData *previous=FindFileEntry(dir,base,ext);
    bool update=previous!=NULL;
    if(previous && previous->m_nFileCRC==crc && previous->TotalDataSize()==size && previous->m_nMetaDataSize==preload)return EPADD_ADDSAMEFILE;
    FileTree tree;
    if(!ReadTree(m_DirectoryData.Base(),m_DirectoryData.Count(),tree))return EPADD_ERROR;
    uint32 body=size-preload;
    Bytes record(8+10*parts+preload);
    memcpy(record.data(),&crc,4);memcpy(record.data()+4,&preload,2);
    for(int part=0;part<parts;++part)
    {
        uint32 offset=0;uint16 chunk=0x7fff;
        if(multi)
        {
            if(m_nWriteOffset>m_nWriteChunkSize && m_ChunkWriteHandle)
            {CloseWriteHandle();++m_nChunkWriteIndex;m_nWriteOffset=0;}
            if(m_nChunkWriteIndex>=0x7fff)return EPADD_ERROR;
            chunk=(uint16)m_nChunkWriteIndex;
            FileHandle_t file=GetWriteHandle(chunk);if(!file)return EPADD_ERROR;
            offset=m_nWriteOffset;
            if(body>(uint32)(INT_MAX-m_nWriteOffset))return EPADD_ERROR;
            if(m_pFileSystem->Write((uint8*)data+preload,body,file)!=(int)body)return EPADD_ERROR;
            m_nWriteOffset+=body;
            m_pFileSystem->Flush(file);
        }
        else
        {
            offset=m_EmbeddedChunkData.Count();
            if(body>(uint32)(INT_MAX-m_EmbeddedChunkData.Count()))return EPADD_ERROR;
            m_EmbeddedChunkData.SetCountNonDestructively(offset+body);
            for(uint32 i=0;i<body;++i)m_EmbeddedChunkData[offset+i]=((uint8*)data)[preload+i];
        }
        uint8 *descriptor=record.data()+6+10*part;
        memcpy(descriptor,&chunk,2);memcpy(descriptor+2,&offset,4);memcpy(descriptor+6,&body,4);
    }
    size_t terminator=6+10*parts;
    record[terminator]=record[terminator+1]=0xff;
    memcpy(record.data()+terminator+2,data,preload);
    auto &directoryFiles=tree[ext][dir];
    for(auto it=directoryFiles.begin();it!=directoryFiles.end();++it)
        if(it->first==base){directoryFiles.erase(it);break;}
    directoryFiles[base]=record;
    Bytes directory=WriteTree(tree);
    for(int i=0;i<ARRAYSIZE(m_pExtensionData);++i)m_pExtensionData[i].Purge();
    m_DirectoryData.SetCount((int)directory.size());memcpy(m_DirectoryData.Base(),directory.data(),directory.size());
    BuildHashTables();
    return update?EPADD_UPDATEFILE:EPADD_NEWFILE;
}

void CPackedStore::Write()
{
    if(!m_pFileSystem)return;
    CloseWriteHandle();
    char name[MAX_PATH];GetDataFileName(name,0x7fff);
    FileHandle_t file=m_pFileSystem->Open(name,"wb");
    if(!file){Warning("Cannot write VPK directory %s\n",name);return;}
    VpkHeader header={0x55aa1234,1,(uint32)m_DirectoryData.Count()};
    bool ok=m_pFileSystem->Write(&header,sizeof(header),file)==sizeof(header) &&
        m_pFileSystem->Write(m_DirectoryData.Base(),m_DirectoryData.Count(),file)==m_DirectoryData.Count();
    uint8 block[16384];
    for(int pos=0;ok && pos<m_EmbeddedChunkData.Count();)
    {
        int n=MIN((int)sizeof(block),m_EmbeddedChunkData.Count()-pos);
        for(int i=0;i<n;++i)block[i]=m_EmbeddedChunkData[pos+i];
        ok=m_pFileSystem->Write(block,n,file)==n;pos+=n;
    }
    m_pFileSystem->Close(file);
    if(!ok)Warning("Incomplete VPK directory write %s\n",name);
    m_nDirectoryDataSize=m_DirectoryData.Count();
}
