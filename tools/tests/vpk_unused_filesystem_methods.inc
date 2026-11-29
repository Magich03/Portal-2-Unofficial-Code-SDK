// Test-only IFileSystem operations outside the exercised VPK path.
// Fail explicitly if the archive starts relying on one of these operations.
bool IsSteam() const override { fprintf(stderr, "Unexpected filesystem operation: IsSteam\n"); abort(); }
FilesystemMountRetval_t MountSteamContent( int nExtraAppId = -1 ) override { fprintf(stderr, "Unexpected filesystem operation: MountSteamContent\n"); abort(); }
void AddSearchPath( const char *pPath, const char *pathID, SearchPathAdd_t addType = PATH_ADD_TO_TAIL ) override { fprintf(stderr, "Unexpected filesystem operation: AddSearchPath\n"); abort(); }
bool RemoveSearchPath( const char *pPath, const char *pathID = 0 ) override { fprintf(stderr, "Unexpected filesystem operation: RemoveSearchPath\n"); abort(); }
void RemoveAllSearchPaths( void ) override { fprintf(stderr, "Unexpected filesystem operation: RemoveAllSearchPaths\n"); abort(); }
void RemoveSearchPaths( const char *szPathID ) override { fprintf(stderr, "Unexpected filesystem operation: RemoveSearchPaths\n"); abort(); }
void MarkPathIDByRequestOnly( const char *pPathID, bool bRequestOnly ) override { fprintf(stderr, "Unexpected filesystem operation: MarkPathIDByRequestOnly\n"); abort(); }
const char *RelativePathToFullPath( const char *pFileName, const char *pPathID, char *pLocalPath, int localPathBufferSize, PathTypeFilter_t pathFilter = FILTER_NONE, PathTypeQuery_t *pPathType = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: RelativePathToFullPath\n"); abort(); }
int GetSearchPath( const char *pathID, bool bGetPackFiles, char *pPath, int nMaxLen ) override { fprintf(stderr, "Unexpected filesystem operation: GetSearchPath\n"); abort(); }
bool AddPackFile( const char *fullpath, const char *pathID ) override { fprintf(stderr, "Unexpected filesystem operation: AddPackFile\n"); abort(); }
bool RenameFile( char const *pOldPath, char const *pNewPath, const char *pathID = 0 ) override { fprintf(stderr, "Unexpected filesystem operation: RenameFile\n"); abort(); }
bool IsDirectory( const char *pFileName, const char *pathID = 0 ) override { fprintf(stderr, "Unexpected filesystem operation: IsDirectory\n"); abort(); }
void FileTimeToString( char* pStrip, int maxCharsIncludingTerminator, long fileTime ) override { fprintf(stderr, "Unexpected filesystem operation: FileTimeToString\n"); abort(); }
void SetBufferSize( FileHandle_t file, unsigned nBytes ) override { fprintf(stderr, "Unexpected filesystem operation: SetBufferSize\n"); abort(); }
bool EndOfFile( FileHandle_t file ) override { fprintf(stderr, "Unexpected filesystem operation: EndOfFile\n"); abort(); }
int FPrintf( FileHandle_t file, const char *pFormat, ... ) FMTFUNCTION( 3, 4 ) override { fprintf(stderr, "Unexpected filesystem operation: FPrintf\n"); abort(); }
CSysModule *LoadModule( const char *pFileName, const char *pPathID = 0, bool bValidatedDllOnly = true ) override { fprintf(stderr, "Unexpected filesystem operation: LoadModule\n"); abort(); }
void UnloadModule( CSysModule *pModule ) override { fprintf(stderr, "Unexpected filesystem operation: UnloadModule\n"); abort(); }
const char *FindFirst( const char *pWildCard, FileFindHandle_t *pHandle ) override { fprintf(stderr, "Unexpected filesystem operation: FindFirst\n"); abort(); }
const char *FindNext( FileFindHandle_t handle ) override { fprintf(stderr, "Unexpected filesystem operation: FindNext\n"); abort(); }
bool FindIsDirectory( FileFindHandle_t handle ) override { fprintf(stderr, "Unexpected filesystem operation: FindIsDirectory\n"); abort(); }
void FindClose( FileFindHandle_t handle ) override { fprintf(stderr, "Unexpected filesystem operation: FindClose\n"); abort(); }
const char *FindFirstEx( const char *pWildCard, const char *pPathID, FileFindHandle_t *pHandle ) override { fprintf(stderr, "Unexpected filesystem operation: FindFirstEx\n"); abort(); }
const char *GetLocalPath( const char *pFileName, char *pLocalPath, int localPathBufferSize ) override { fprintf(stderr, "Unexpected filesystem operation: GetLocalPath\n"); abort(); }
bool FullPathToRelativePath( const char *pFullpath, char *pRelative, int maxlen ) override { fprintf(stderr, "Unexpected filesystem operation: FullPathToRelativePath\n"); abort(); }
#ifndef DMX_TEST_CURRENT_DIRECTORY
bool GetCurrentDirectory( char* pDirectory, int maxlen ) override { fprintf(stderr, "Unexpected filesystem operation: GetCurrentDirectory\n"); abort(); }
#endif
FileNameHandle_t FindOrAddFileName( char const *pFileName ) override { fprintf(stderr, "Unexpected filesystem operation: FindOrAddFileName\n"); abort(); }
bool String( const FileNameHandle_t& handle, char *buf, int buflen ) override { fprintf(stderr, "Unexpected filesystem operation: String\n"); abort(); }
FSAsyncStatus_t AsyncReadMultiple( const FileAsyncRequest_t *pRequests, int nRequests, FSAsyncControl_t *phControls = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncReadMultiple\n"); abort(); }
FSAsyncStatus_t AsyncAppend(const char *pFileName, const void *pSrc, int nSrcBytes, bool bFreeMemory, FSAsyncControl_t *pControl = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncAppend\n"); abort(); }
FSAsyncStatus_t AsyncAppendFile(const char *pAppendToFileName, const char *pAppendFromFileName, FSAsyncControl_t *pControl = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncAppendFile\n"); abort(); }
void AsyncFinishAll( int iToPriority = 0 ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncFinishAll\n"); abort(); }
void AsyncFinishAllWrites() override { fprintf(stderr, "Unexpected filesystem operation: AsyncFinishAllWrites\n"); abort(); }
FSAsyncStatus_t AsyncFlush() override { fprintf(stderr, "Unexpected filesystem operation: AsyncFlush\n"); abort(); }
bool AsyncSuspend() override { fprintf(stderr, "Unexpected filesystem operation: AsyncSuspend\n"); abort(); }
bool AsyncResume() override { fprintf(stderr, "Unexpected filesystem operation: AsyncResume\n"); abort(); }
FSAsyncStatus_t AsyncBeginRead( const char *pszFile, FSAsyncFile_t *phFile ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncBeginRead\n"); abort(); }
FSAsyncStatus_t AsyncEndRead( FSAsyncFile_t hFile ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncEndRead\n"); abort(); }
FSAsyncStatus_t AsyncFinish( FSAsyncControl_t hControl, bool wait = true ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncFinish\n"); abort(); }
FSAsyncStatus_t AsyncGetResult( FSAsyncControl_t hControl, void **ppData, int *pSize ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncGetResult\n"); abort(); }
FSAsyncStatus_t AsyncAbort( FSAsyncControl_t hControl ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncAbort\n"); abort(); }
FSAsyncStatus_t AsyncStatus( FSAsyncControl_t hControl ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncStatus\n"); abort(); }
FSAsyncStatus_t AsyncSetPriority(FSAsyncControl_t hControl, int newPriority) override { fprintf(stderr, "Unexpected filesystem operation: AsyncSetPriority\n"); abort(); }
void AsyncAddRef( FSAsyncControl_t hControl ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncAddRef\n"); abort(); }
void AsyncRelease( FSAsyncControl_t hControl ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncRelease\n"); abort(); }
WaitForResourcesHandle_t WaitForResources( const char *resourcelist ) override { fprintf(stderr, "Unexpected filesystem operation: WaitForResources\n"); abort(); }
bool GetWaitForResourcesProgress( WaitForResourcesHandle_t handle, float *progress , bool *complete ) override { fprintf(stderr, "Unexpected filesystem operation: GetWaitForResourcesProgress\n"); abort(); }
void CancelWaitForResources( WaitForResourcesHandle_t handle ) override { fprintf(stderr, "Unexpected filesystem operation: CancelWaitForResources\n"); abort(); }
int HintResourceNeed( const char *hintlist, int forgetEverything ) override { fprintf(stderr, "Unexpected filesystem operation: HintResourceNeed\n"); abort(); }
bool IsFileImmediatelyAvailable(const char *pFileName) override { fprintf(stderr, "Unexpected filesystem operation: IsFileImmediatelyAvailable\n"); abort(); }
void GetLocalCopy( const char *pFileName ) override { fprintf(stderr, "Unexpected filesystem operation: GetLocalCopy\n"); abort(); }
void PrintOpenedFiles( void ) override { fprintf(stderr, "Unexpected filesystem operation: PrintOpenedFiles\n"); abort(); }
void PrintSearchPaths( void ) override { fprintf(stderr, "Unexpected filesystem operation: PrintSearchPaths\n"); abort(); }
void SetWarningFunc( void (*pfnWarning)( const char *fmt, ... ) ) override { fprintf(stderr, "Unexpected filesystem operation: SetWarningFunc\n"); abort(); }
void SetWarningLevel( FileWarningLevel_t level ) override { fprintf(stderr, "Unexpected filesystem operation: SetWarningLevel\n"); abort(); }
void AddLoggingFunc( void (*pfnLogFunc)( const char *fileName, const char *accessType ) ) override { fprintf(stderr, "Unexpected filesystem operation: AddLoggingFunc\n"); abort(); }
void RemoveLoggingFunc( FileSystemLoggingFunc_t logFunc ) override { fprintf(stderr, "Unexpected filesystem operation: RemoveLoggingFunc\n"); abort(); }
const FileSystemStatistics *GetFilesystemStatistics() override { fprintf(stderr, "Unexpected filesystem operation: GetFilesystemStatistics\n"); abort(); }
#ifndef BITMAP_TEST_OPENEX
FileHandle_t OpenEx( const char *pFileName, const char *pOptions, unsigned flags = 0, const char *pathID = 0, char **ppszResolvedFilename = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: OpenEx\n"); abort(); }
#endif
int ReadEx( void* pOutput, int sizeDest, int size, FileHandle_t file ) override { fprintf(stderr, "Unexpected filesystem operation: ReadEx\n"); abort(); }
int ReadFileEx( const char *pFileName, const char *pPath, void **ppBuf, bool bNullTerminate = false, bool bOptimalAlloc = false, int nMaxBytes = 0, int nStartingByte = 0, FSAllocFunc_t pfnAlloc = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: ReadFileEx\n"); abort(); }
FileNameHandle_t FindFileName( char const *pFileName ) override { fprintf(stderr, "Unexpected filesystem operation: FindFileName\n"); abort(); }
#ifdef TRACK_BLOCKING_IO
void EnableBlockingFileAccessTracking( bool state ) override { fprintf(stderr, "Unexpected filesystem operation: EnableBlockingFileAccessTracking\n"); abort(); }
bool IsBlockingFileAccessEnabled() const override { fprintf(stderr, "Unexpected filesystem operation: IsBlockingFileAccessEnabled\n"); abort(); }
IBlockingFileItemList *RetrieveBlockingFileAccessInfo() override { fprintf(stderr, "Unexpected filesystem operation: RetrieveBlockingFileAccessInfo\n"); abort(); }
#endif
void SetupPreloadData() override { fprintf(stderr, "Unexpected filesystem operation: SetupPreloadData\n"); abort(); }
void DiscardPreloadData() override { fprintf(stderr, "Unexpected filesystem operation: DiscardPreloadData\n"); abort(); }
KeyValues *LoadKeyValues( KeyValuesPreloadType_t type, char const *filename, char const *pPathID = 0 ) override { fprintf(stderr, "Unexpected filesystem operation: LoadKeyValues\n"); abort(); }
bool LoadKeyValues( KeyValues& head, KeyValuesPreloadType_t type, char const *filename, char const *pPathID = 0 ) override { fprintf(stderr, "Unexpected filesystem operation: LoadKeyValues\n"); abort(); }
FSAsyncStatus_t AsyncWrite(const char *pFileName, const void *pSrc, int nSrcBytes, bool bFreeMemory, bool bAppend = false, FSAsyncControl_t *pControl = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncWrite\n"); abort(); }
FSAsyncStatus_t AsyncWriteFile(const char *pFileName, const CUtlBuffer *pSrc, int nSrcBytes, bool bFreeMemory, bool bAppend = false, FSAsyncControl_t *pControl = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncWriteFile\n"); abort(); }
FSAsyncStatus_t AsyncReadMultipleCreditAlloc( const FileAsyncRequest_t *pRequests, int nRequests, const char *pszFile, int line, FSAsyncControl_t *phControls = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncReadMultipleCreditAlloc\n"); abort(); }
FSAsyncStatus_t AsyncDirectoryScan( const char* pSearchSpec, bool recurseFolders, void* pContext, FSAsyncScanAddFunc_t pfnAdd, FSAsyncScanCompleteFunc_t pfnDone, FSAsyncControl_t *pControl = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: AsyncDirectoryScan\n"); abort(); }
bool GetFileTypeForFullPath( char const *pFullPath, wchar_t *buf, size_t bufSizeInBytes ) override { fprintf(stderr, "Unexpected filesystem operation: GetFileTypeForFullPath\n"); abort(); }
bool ReadToBuffer( FileHandle_t hFile, CUtlBuffer &buf, int nMaxBytes = 0, FSAllocFunc_t pfnAlloc = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: ReadToBuffer\n"); abort(); }
bool GetOptimalIOConstraints( FileHandle_t hFile, unsigned *pOffsetAlign, unsigned *pSizeAlign, unsigned *pBufferAlign ) override { fprintf(stderr, "Unexpected filesystem operation: GetOptimalIOConstraints\n"); abort(); }
void *AllocOptimalReadBuffer( FileHandle_t hFile, unsigned nSize = 0, unsigned nOffset = 0 ) override { fprintf(stderr, "Unexpected filesystem operation: AllocOptimalReadBuffer\n"); abort(); }
void FreeOptimalReadBuffer( void * ) override { fprintf(stderr, "Unexpected filesystem operation: FreeOptimalReadBuffer\n"); abort(); }
void BeginMapAccess() override { fprintf(stderr, "Unexpected filesystem operation: BeginMapAccess\n"); abort(); }
void EndMapAccess() override { fprintf(stderr, "Unexpected filesystem operation: EndMapAccess\n"); abort(); }
bool FullPathToRelativePathEx( const char *pFullpath, const char *pPathId, char *pRelative, int maxlen ) override { fprintf(stderr, "Unexpected filesystem operation: FullPathToRelativePathEx\n"); abort(); }
int GetPathIndex( const FileNameHandle_t &handle ) override { fprintf(stderr, "Unexpected filesystem operation: GetPathIndex\n"); abort(); }
long GetPathTime( const char *pPath, const char *pPathID ) override { fprintf(stderr, "Unexpected filesystem operation: GetPathTime\n"); abort(); }
DVDMode_t GetDVDMode() override { fprintf(stderr, "Unexpected filesystem operation: GetDVDMode\n"); abort(); }
void EnableWhitelistFileTracking( bool bEnable ) override { fprintf(stderr, "Unexpected filesystem operation: EnableWhitelistFileTracking\n"); abort(); }
void RegisterFileWhitelist( IFileList *pWantCRCList, IFileList *pAllowFromDiskList, IFileList **pFilesToReload ) override { fprintf(stderr, "Unexpected filesystem operation: RegisterFileWhitelist\n"); abort(); }
void MarkAllCRCsUnverified() override { fprintf(stderr, "Unexpected filesystem operation: MarkAllCRCsUnverified\n"); abort(); }
void CacheFileCRCs( const char *pPathname, ECacheCRCType eType, IFileList *pFilter ) override { fprintf(stderr, "Unexpected filesystem operation: CacheFileCRCs\n"); abort(); }
EFileCRCStatus CheckCachedFileCRC( const char *pPathID, const char *pRelativeFilename, CRC32_t *pCRC ) override { fprintf(stderr, "Unexpected filesystem operation: CheckCachedFileCRC\n"); abort(); }
int GetUnverifiedCRCFiles( CUnverifiedCRCFile *pFiles, int nMaxFiles ) override { fprintf(stderr, "Unexpected filesystem operation: GetUnverifiedCRCFiles\n"); abort(); }
int GetWhitelistSpewFlags() override { fprintf(stderr, "Unexpected filesystem operation: GetWhitelistSpewFlags\n"); abort(); }
void SetWhitelistSpewFlags( int flags ) override { fprintf(stderr, "Unexpected filesystem operation: SetWhitelistSpewFlags\n"); abort(); }
void InstallDirtyDiskReportFunc( FSDirtyDiskReportFunc_t func ) override { fprintf(stderr, "Unexpected filesystem operation: InstallDirtyDiskReportFunc\n"); abort(); }
bool IsLaunchedFromXboxHDD() override { fprintf(stderr, "Unexpected filesystem operation: IsLaunchedFromXboxHDD\n"); abort(); }
bool IsInstalledToXboxHDDCache() override { fprintf(stderr, "Unexpected filesystem operation: IsInstalledToXboxHDDCache\n"); abort(); }
bool IsDVDHosted() override { fprintf(stderr, "Unexpected filesystem operation: IsDVDHosted\n"); abort(); }
bool IsInstallAllowed() override { fprintf(stderr, "Unexpected filesystem operation: IsInstallAllowed\n"); abort(); }
int GetSearchPathID( char *pPath, int nMaxLen ) override { fprintf(stderr, "Unexpected filesystem operation: GetSearchPathID\n"); abort(); }
bool FixupSearchPathsAfterInstall() override { fprintf(stderr, "Unexpected filesystem operation: FixupSearchPathsAfterInstall\n"); abort(); }
FSDirtyDiskReportFunc_t GetDirtyDiskReportFunc() override { fprintf(stderr, "Unexpected filesystem operation: GetDirtyDiskReportFunc\n"); abort(); }
void AddVPKFile( char const *pszName, SearchPathAdd_t addType = PATH_ADD_TO_TAIL ) override { fprintf(stderr, "Unexpected filesystem operation: AddVPKFile\n"); abort(); }
void RemoveVPKFile( char const *pszName ) override { fprintf(stderr, "Unexpected filesystem operation: RemoveVPKFile\n"); abort(); }
void GetVPKFileNames( CUtlVector<CUtlString> &destVector ) override { fprintf(stderr, "Unexpected filesystem operation: GetVPKFileNames\n"); abort(); }
void RemoveAllMapSearchPaths() override { fprintf(stderr, "Unexpected filesystem operation: RemoveAllMapSearchPaths\n"); abort(); }
void SyncDvdDevCache() override { fprintf(stderr, "Unexpected filesystem operation: SyncDvdDevCache\n"); abort(); }
bool GetStringFromKVPool( CRC32_t poolKey, unsigned int key, char *pOutBuff, int buflen ) override { fprintf(stderr, "Unexpected filesystem operation: GetStringFromKVPool\n"); abort(); }
bool DiscoverDLC( int iController ) override { fprintf(stderr, "Unexpected filesystem operation: DiscoverDLC\n"); abort(); }
int IsAnyDLCPresent( bool *pbDLCSearchPathMounted = NULL ) override { fprintf(stderr, "Unexpected filesystem operation: IsAnyDLCPresent\n"); abort(); }
bool GetAnyDLCInfo( int iDLC, unsigned int *pLicenseMask, wchar_t *pTitleBuff, int nOutTitleSize ) override { fprintf(stderr, "Unexpected filesystem operation: GetAnyDLCInfo\n"); abort(); }
int IsAnyCorruptDLC() override { fprintf(stderr, "Unexpected filesystem operation: IsAnyCorruptDLC\n"); abort(); }
bool GetAnyCorruptDLCInfo( int iCorruptDLC, wchar_t *pTitleBuff, int nOutTitleSize ) override { fprintf(stderr, "Unexpected filesystem operation: GetAnyCorruptDLCInfo\n"); abort(); }
bool AddDLCSearchPaths() override { fprintf(stderr, "Unexpected filesystem operation: AddDLCSearchPaths\n"); abort(); }
bool IsSpecificDLCPresent( unsigned int nDLCPackage ) override { fprintf(stderr, "Unexpected filesystem operation: IsSpecificDLCPresent\n"); abort(); }
void SetIODelayAlarm( float flThreshhold ) override { fprintf(stderr, "Unexpected filesystem operation: SetIODelayAlarm\n"); abort(); }
