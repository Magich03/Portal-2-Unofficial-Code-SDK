// Native Portal 2 VPK implementation. Shared directory helpers adapted from
// the supplied P2ASW packedstore.cpp (Valve copyright retained).
//========= Copyright Valve Corporation, All rights reserved. ============//
#include <stdio.h>
#include <limits.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "vpklib/packedstore.h"
#include "tier1/generichash.h"
#include "tier1/checksum_crc.h"
#include "tier1/strtools.h"
#define VPKFILENUMBER_EMBEDDED_IN_DIR_FILE 0x7fff

typedef uint16 PackFileIndex_t;
#define PACKFILEINDEX_END 0xffff


#pragma pack(1)
struct CFilePartDescr
{
	PackFileIndex_t m_nFileNumber;
	uint32 m_nFileDataOffset;
	uint32 m_nFileDataSize;
};


struct CFileHeaderFixedData
{
	uint32 m_nFileCRC;
	uint16 m_nMetaDataSize;
	CFilePartDescr m_PartDescriptors[1];					// variable length

	FORCEINLINE const void *MetaData(void) const;

	FORCEINLINE const CFilePartDescr *FileData(int nPart = 0) const;

	uint32 TotalDataSize(void) const
	{
		return m_nMetaDataSize + m_PartDescriptors[0].m_nFileDataSize;
	}

	size_t HeaderSizeIncludingMetaData(void) const
	{
		size_t nRet = sizeof(*this) - sizeof(m_PartDescriptors)+m_nMetaDataSize;
		// see how many parts we have and count the size of their descriptors
		CFilePartDescr const *pPart = m_PartDescriptors;
		while (pPart->m_nFileNumber != PACKFILEINDEX_END)
		{
			nRet += sizeof(CFilePartDescr);
			pPart++;
		}
		nRet += sizeof(PackFileIndex_t);					// count terminator
		return nRet;
	}

};
#pragma pack()

#define PACKEDFILE_DIR_HASH_SIZE 43

static int s_FileHeaderSize(char const *pName, int nNumDataParts, int nNumMetaDataBytes)
{
	return 1 + strlen(pName) + 							// name plus nul
		sizeof(uint32)+									// file crc
		sizeof(uint16)+ 									// meta data size
		nNumMetaDataBytes +									// metadata
		nNumDataParts * sizeof(CFilePartDescr)+			// part data
		sizeof(PackFileIndex_t);							// part data 0xff end marker
}

class CFileDirectoryData
{
public:
	CFileDirectoryData *m_pNext;
	char const *m_Name;

};



// hash chain for accelerating file lookups. We can find an extension by hash, and find the
// directories containing files with this extension by another hash
class CFileExtensionData
{
public:
	CFileExtensionData *m_pNext;							// next one that has the same hash
	char const *m_Name;						// points at extension string within the directory data
	// nodes for each directory containing a file of this type
	CUtlIntrusiveList<CFileDirectoryData> m_pDirectoryHashTable[PACKEDFILE_DIR_HASH_SIZE];

	~CFileExtensionData(void)
	{
		for (int i = 0; i < ARRAYSIZE(m_pDirectoryHashTable); i++)
		{
			m_pDirectoryHashTable[i].Purge();
		}
	}

};


static int SkipFile(char const * &pData)					// returns highest file index
{
	int nHighestChunkIndex = -1;
	pData += 1 + V_strlen(pData);
	pData += sizeof(uint32);
	int nMetaDataSize = *(reinterpret_cast<uint16 const *>(pData));
	pData += sizeof(uint16);
	while (*((PackFileIndex_t const *)pData) != PACKFILEINDEX_END)
	{
		int nIdx = reinterpret_cast<CFilePartDescr const *>(pData)->m_nFileNumber;

		if (nIdx != VPKFILENUMBER_EMBEDDED_IN_DIR_FILE)
			nHighestChunkIndex = MAX(nHighestChunkIndex, nIdx);
		pData += sizeof(CFilePartDescr);
	}
	pData += sizeof(PackFileIndex_t);
	pData += nMetaDataSize;
	return nHighestChunkIndex;
}

static inline int SkipAllFilesInDir(char const * & pData)
{
	int nHighestChunkIndex = -1;
	pData += 1 + strlen(pData);					// skip dir name
	// now, march through all the files
	while (*pData)									// until we're out of files to look at
	{
		int nSkipIndex = SkipFile(pData);
		nHighestChunkIndex = MAX(nHighestChunkIndex, nSkipIndex);
	}
	pData++;												// skip end marker
	return nHighestChunkIndex;
}


CFileHeaderFixedData *CPackedStore::FindFileEntry(char const *pDirname, char const *pBaseName, char const *pExtension, uint8 **pExtBaseOut, uint8 **pNameBaseOut)
{
	if (pExtBaseOut)
		*pExtBaseOut = NULL;
	if (pNameBaseOut)
		*pNameBaseOut = NULL;

	int nExtensionHash = HashString(pExtension) % PACKEDFILE_EXT_HASH_SIZE;
	CFileExtensionData const *pExt = m_pExtensionData[nExtensionHash].FindNamedNodeCaseSensitive(pExtension);
	if (pExt)
	{
		int nDirHash = HashString(pDirname) % PACKEDFILE_DIR_HASH_SIZE;
		CFileDirectoryData const *pDir = pExt->m_pDirectoryHashTable[nDirHash].FindNamedNodeCaseSensitive(pDirname);
		if (pDir)
		{
			if (pExtBaseOut)
				*pExtBaseOut = (uint8 *)pDir;
			// we found the right directory. now, sequential search. data is heavily packed, so
			// this is a little awkward. See fileformat.txt
			char const *pData = pDir->m_Name;
			pData += 1 + strlen(pData);					// skip dir name
			// now, march through all the files
			while (*pData)									// until we're out of files to look at
			{
				if (!V_strcmp(pData, pBaseName))		// found it?
				{
					if (pNameBaseOut)
						*pNameBaseOut = (uint8 *)pData;

					return (CFileHeaderFixedData *)(pData + 1 + V_strlen(pData)); // return header
				}
				// this isn't it - skip over it
				SkipFile(pData);
			}
		}
	}
	return NULL;
}


const void *CFileHeaderFixedData::MetaData(void) const
{
	if (!m_nMetaDataSize)
		return NULL;
	const CFilePartDescr *ret = &(m_PartDescriptors[0]);
	while (ret->m_nFileNumber != PACKFILEINDEX_END)
		ret++;
	return reinterpret_cast<uint8 const *>(ret)+sizeof(PackFileIndex_t);
}

CFilePartDescr const *CFileHeaderFixedData::FileData(int nPart) const
{
	return m_PartDescriptors + nPart;
}


void CPackedStore::BuildHashTables(void)
{
	m_nHighestChunkFileIndex = -1;
	for (int i = 0; i < ARRAYSIZE(m_pExtensionData); i++)
	{
		m_pExtensionData[i].Purge();
	}
	char const *pData = reinterpret_cast< char const *>(DirectoryData());
	while (*pData)
	{
		// for each extension
		int nExtensionHash = HashString(pData) % PACKEDFILE_EXT_HASH_SIZE;
		CFileExtensionData *pNewExt = new CFileExtensionData;
		pNewExt->m_Name = pData;
		m_pExtensionData[nExtensionHash].AddToHead(pNewExt);
		// now, iterate over all directories associated with this extension
		pData += 1 + strlen(pData);
		while (*pData)
		{
			int nDirHash = HashString(pData) % PACKEDFILE_DIR_HASH_SIZE;
			CFileDirectoryData *pNewDir = new CFileDirectoryData;
			pNewDir->m_Name = pData;
			pNewExt->m_pDirectoryHashTable[nDirHash].AddToHead(pNewDir);
			int nDirChunk = SkipAllFilesInDir(pData);
			m_nHighestChunkFileIndex = MAX(m_nHighestChunkFileIndex, nDirChunk);
		}
		// step past \0
		pData++;
	}
}


bool CPackedStore::IsEmpty(void) const
{
	return (m_DirectoryData.Count() <= 1);
}

void SplitFileComponents(char const *pFileName, char *pDirOut, char *pBaseOut, char *pExtOut)
{
	char pTmpDirOut[MAX_PATH];
	V_ExtractFilePath(pFileName, pTmpDirOut, MAX_PATH);
	// now, pTmpDirOut to pDirOut, except when we find more then one '\' in a row, only output one
	char *pOutDirPtr = pDirOut;
	for (char *pDirInPtr = pTmpDirOut; *pDirInPtr; pDirInPtr++)
	{
		char c = *(pDirInPtr);
		*(pOutDirPtr++) = c;
		// if we copied a \, skip all subsequent slashes
		while ((c == '\\') && (pDirInPtr[1] == c))
		{
			pDirInPtr++;
		}
	}
	*(pOutDirPtr) = 0;									// null terminate

	if (!pDirOut[0])
		strcpy(pDirOut, " ");								// blank dir name
	V_strcpy(pBaseOut, V_UnqualifiedFileName(pFileName));
	char *pDot = strrchr(pBaseOut, '.');
	if (pDot)
	{
		*pDot = 0;
		V_strncpy(pExtOut, pDot + 1, MAX_PATH);
	}
	else
	{
		pExtOut[0] = ' ';
		pExtOut[1] = 0;
	}

	V_FixSlashes(pDirOut, '/');
	V_strlower(pDirOut);

	// the game sometimes asks for paths like dir1/../dir2/ we will replace this with dir2/. This
	// one line of perl code sucks in c++.
	for (;;)
	{
		char *pDotDot = V_strstr(pDirOut + 1, "/../");		// start at second char. we don't want a beginning /
		if (!pDotDot)
		{
			break;
		}
		// search backwards from the /.. for the previous directory part
		char *pPrevSlash = pDotDot - 1;
		while ((pPrevSlash > pDirOut) && (pPrevSlash[0] != '/'))
		{
			pPrevSlash--;
		}
		// if our path was dir0/dir1/../dir2, we are now pointing at "/dir1".
		// is strmove in all compilers? that would be better than this loop
		char *pStrIn = pDotDot + 3;
		for (;;)
		{
			*pPrevSlash = *pStrIn;
			if (pStrIn[0])
			{
				++pPrevSlash;
				++pStrIn;
			}
			else
			{
				break;
			}
		}
	}


	char *pLastDirChar = pDirOut + strlen(pDirOut) - 1;
	if ((pLastDirChar[0] == '/') || (pLastDirChar[0] == '\\'))
		*pLastDirChar = 0;									// kill trailing slash
	V_strlower(pBaseOut);
	V_strlower(pExtOut);
}

CPackedStoreFileHandle CPackedStore::OpenFile(char const *pFileName)
{
	char dirName[MAX_PATH];
	char baseName[MAX_PATH];
	char extName[MAX_PATH];

	// Fix up the filename first
	char tempFileName[MAX_PATH];

	V_strncpy( tempFileName, pFileName, sizeof( tempFileName ) );
	V_FixSlashes( tempFileName, CORRECT_PATH_SEPARATOR );
//	V_RemoveDotSlashes( tempFileName, CORRECT_PATH_SEPARATOR, true );
	V_FixDoubleSlashes( tempFileName );
	if ( !V_IsAbsolutePath( tempFileName ) )
	{
		V_strlower( tempFileName );
	}
	
	SplitFileComponents( tempFileName, dirName, baseName, extName );

	CPackedStoreFileHandle ret;

	CFileHeaderFixedData *pHeader = FindFileEntry( dirName, baseName, extName, NULL, &( ret.m_pDirFileNamePtr ) );
	
	if ( pHeader )
	{
		ret.m_nFileNumber = pHeader->m_PartDescriptors[0].m_nFileNumber;
		ret.m_nFileOffset = pHeader->m_PartDescriptors[0].m_nFileDataOffset;
		ret.m_nFileSize = pHeader->m_PartDescriptors[0].m_nFileDataSize + pHeader->m_nMetaDataSize;
		ret.m_nCurrentFileOffset = 0;
		ret.m_pMetaData = pHeader->MetaData();
		ret.m_nMetaDataSize = pHeader->m_nMetaDataSize;
  		ret.m_pHeaderData = pHeader;
		ret.m_pOwner = this;
	}
	else
	{
		ret.m_nFileNumber = -1;
		ret.m_pOwner = NULL;
	}
	return ret;

}


#include "packedstore_native_io.inc"

#include "packedstore_native_listing.inc"
