//========= Copyright Valve Corporation, All rights reserved. ============//
// Directory enumeration adapted from the supplied packedstore implementation.
#include "tier1/utldict.h"
#include <set>
int CPackedStore::GetFileList(CUtlStringList &outFilenames, bool bFormattedOutput, bool bSortedOutput)
{
	return GetFileList(NULL, outFilenames, bFormattedOutput, bSortedOutput);
}

int CPackedStore::GetFileList(const char *pWildCard, CUtlStringList &outFilenames, bool bFormattedOutput, bool bSortedOutput)
{
	// Separate the wildcard base from the extension
	char szWildCardPath[MAX_PATH];
	char szWildCardBase[64];
	char szWildCardExt[20];
	bool bNoBaseWildcard = false;
	bool bNoExtWildcard = false;

	szWildCardPath[0] = szWildCardExt[0] = szWildCardBase[0] = NULL;

	// Parse the wildcard string into a base and extension used for string comparisons
	if (pWildCard)
	{
		V_ExtractFilePath(pWildCard, szWildCardPath, sizeof(szWildCardPath));
		V_FixSlashes(szWildCardPath, '/');

		V_FileBase(pWildCard, szWildCardBase, sizeof(szWildCardBase));
		V_ExtractFileExtension(pWildCard, szWildCardExt, sizeof(szWildCardExt));

		// Remove '*' from the base and extension strings so that the string comparison calls will match
		char *pcStar = strchr(szWildCardBase, '*');
		pcStar ? *pcStar = NULL : bNoBaseWildcard = true;
		pcStar = strchr(szWildCardExt, '*');
		pcStar ? *pcStar = NULL : bNoExtWildcard = true;
	}

	char const *pData = reinterpret_cast< char const *>(DirectoryData());
	while (*pData)
	{
		// for each extension
		char pszCurExtension[MAX_PATH];
		if (pData[0] != ' ')
			sprintf(pszCurExtension, ".%s", pData);
		else
			pszCurExtension[0] = 0;
		// now, iterate over all directories associated with this extension
		pData += 1 + strlen(pData);
		while (*pData)
		{
			char pszCurDir[MAX_PATH];
			if (pData[0] != ' ')
				sprintf(pszCurDir, "%s/", pData);
			else
				pszCurDir[0] = 0;
			pData += 1 + strlen(pData);					// skip dir name
			// now, march through all the files
			while (*pData)									// until we're out of files to look at
			{
				char pszFNameOut[MAX_PATH * 2];
				if (bFormattedOutput)
				{
					CFileHeaderFixedData const *pHeader = reinterpret_cast< CFileHeaderFixedData const *>(pData + 1 + strlen(pData));
					sprintf(pszFNameOut, "%s%s%s crc=0x%x metadatasz=%d", pszCurDir, pData, pszCurExtension, pHeader->m_nFileCRC, pHeader->m_nMetaDataSize);
					CFilePartDescr const *pPart = &(pHeader->m_PartDescriptors[0]);
					while (pPart->m_nFileNumber != PACKFILEINDEX_END)
					{
						sprintf(pszFNameOut + strlen(pszFNameOut), " fnumber=%d ofs=0x%x sz=%d",
							pPart->m_nFileNumber, pPart->m_nFileDataOffset, pPart->m_nFileDataSize);
						pPart++;
					}
				}
				else
				{
					V_strncpy(pszFNameOut, pszCurDir, sizeof(pszFNameOut));
					V_strncat(pszFNameOut, pData, sizeof(pszFNameOut));
					V_strncat(pszFNameOut, pszCurExtension, sizeof(pszFNameOut));
				}
				SkipFile(pData);

				bool matches = true;

				if (pWildCard)
				{
					// See if the filename matches the wildcards
					char szFNameOutPath[MAX_PATH];
					char szFNameOutBase[64];
					char szFNameOutExt[20];

					V_ExtractFilePath(pszFNameOut, szFNameOutPath, sizeof(szFNameOutPath));
					V_FileBase(pszFNameOut, szFNameOutBase, sizeof(szFNameOutBase));
					V_ExtractFileExtension(pszFNameOut, szFNameOutExt, sizeof(szFNameOutExt));

					matches = !V_strnicmp(szFNameOutPath, szWildCardPath, sizeof(szWildCardPath));
					matches = matches && (!V_strlen(szWildCardExt) || bNoExtWildcard ? 0 == V_strnicmp(szFNameOutExt, szWildCardExt, strlen(szWildCardExt)) : 0 != V_stristr(szFNameOutExt, szWildCardExt));
					matches = matches && (!V_strlen(szWildCardBase) || bNoBaseWildcard ? 0 == V_strnicmp(szFNameOutBase, szWildCardBase, strlen(szWildCardBase)) : 0 != V_stristr(szFNameOutBase, szWildCardBase));
				}

				// Add the file to the output list
				if (matches)
				{
					char *pFName = new char[1 + strlen(pszFNameOut)];
					strcpy(pFName, pszFNameOut);
					outFilenames.AddToTail(pFName);
				}
			}
			pData++;												// skip end marker
		}
		pData++;												// skip end marker
	}

	if (bSortedOutput)
	{
		outFilenames.Sort(&CUtlStringList::SortFunc);
	}

	return outFilenames.Count();
}


int CPackedStore::GetFileAndDirLists(CUtlStringList &outDirnames, CUtlStringList &outFilenames, bool bSortedOutput)
{
	return GetFileAndDirLists(NULL, outDirnames, outFilenames, bSortedOutput);
}

void CPackedStore::BuildFindFirstCache()
{
	CUtlStringList allVPKFiles;
	char szLastDirFound[MAX_PATH];

	// Init
	V_strncpy(szLastDirFound, "$$$$$$$HighlyUnlikelyPathForInitializationPurposes#######", sizeof(szLastDirFound));
	FOR_EACH_MAP(m_dirContents, old) { m_dirContents[old]->PurgeAndDeleteElements(); delete m_dirContents[old]; }
	m_dirContents.RemoveAll();
	m_directoryList.PurgeAndDeleteElements();
	m_dirContents.SetLessFunc(DefLessFunc(int));

	// Get all files in the VPK
	GetFileList(allVPKFiles, false, true);

	// Add directories to directory list and files into map
	FOR_EACH_VEC(allVPKFiles, i)
	{
		char szFilePath[MAX_PATH];

		V_ExtractFilePath(allVPKFiles[i], szFilePath, sizeof(szFilePath));
		// Native cache retains the trailing slash used by path comparisons.

		// New directory
		if (V_strnicmp(szFilePath, szLastDirFound, sizeof(szLastDirFound)))
		{
			// Mark the new one as the last one encountered
			V_strncpy(szLastDirFound, szFilePath, sizeof(szFilePath));

			// Add it
			m_directoryList.CopyAndAddToTail(szFilePath);
			m_dirContents.Insert(m_directoryList.Count(), new CUtlStringList()); // Freed in destructor
		}

		unsigned short nIndex = m_dirContents.Find(m_directoryList.Count());
		CUtlStringList *pList = m_dirContents.Element(nIndex);

		pList->CopyAndAddToTail(V_UnqualifiedFileName(allVPKFiles[i]));
	}
	allVPKFiles.PurgeAndDeleteElements();
}

int CPackedStore::GetFileAndDirLists(const char *pattern, CUtlStringList &directories,
    CUtlStringList &files, bool sorted)
{
    char path[MAX_PATH]={0},base[64]={0},extension[20]={0};
    bool exactExtension=false;
    if(pattern)
    {
        V_ExtractFilePath(pattern,path,sizeof(path));V_FixSlashes(path,'/');
        V_FileBase(pattern,base,sizeof(base));V_ExtractFileExtension(pattern,extension,sizeof(extension));
        char *star=strchr(base,'*');if(star)*star=0;
        star=strchr(extension,'*');if(star)*star=0;else exactExtension=true;
    }
    else V_strncpy(path,"/",sizeof(path));
    if(!m_directoryList.Count())BuildFindFirstCache();
    int pathLength=V_strlen(path),baseLength=V_strlen(base),extensionLength=V_strlen(extension);
    std::set<std::string> added;
    FOR_EACH_VEC(m_directoryList,i)
    {
        const char *directory=m_directoryList[i];
        if(pathLength?V_strnicmp(directory,path,pathLength)!=0:directory[0]!=0)continue;
        char subdirectory[64];V_strncpy(subdirectory,directory+pathLength,sizeof(subdirectory));
        char *slash=strchr(subdirectory,'/');if(slash)*slash=0;
        if(!subdirectory[0] || (baseLength && V_strnicmp(subdirectory,base,baseLength)))continue;
        char full[MAX_PATH];V_strncpy(full,path,sizeof(full));V_strncat(full,subdirectory,sizeof(full));
        std::string key=full;std::transform(key.begin(),key.end(),key.begin(),[](char c){return (char)tolower((unsigned char)c);});
        if(added.insert(key).second)directories.CopyAndAddToTail(full);
    }
    FOR_EACH_VEC(m_directoryList,i)
    {
        if(V_strnicmp(path,m_directoryList[i],sizeof(path)))continue;
        unsigned short index=m_dirContents.Find(i+1);
        if(index==m_dirContents.InvalidIndex())continue;
        CUtlStringList &cached=*m_dirContents[index];
        FOR_EACH_VEC(cached,j)
        {
            if(pattern)
            {
                char fileBase[64],fileExt[20];
                V_FileBase(cached[j],fileBase,sizeof(fileBase));V_ExtractFileExtension(cached[j],fileExt,sizeof(fileExt));
                // The reference stops this directory's scan on the first base mismatch.
                if(V_strnicmp(base,fileBase,baseLength))break;
                bool match=(!extensionLength || exactExtension)?
                    V_strnicmp(fileExt,extension,extensionLength)==0:V_stristr(fileExt,extension)!=NULL;
                if(!match)continue;
            }
            bool found=false;
            FOR_EACH_VEC(files,k)if(!V_strncmp(files[k],cached[j],V_strlen(cached[j]))){found=true;break;}
            if(!found)files.CopyAndAddToTail(cached[j]);
        }
    }
    if(sorted){directories.Sort(&CUtlStringList::SortFunc);files.Sort(&CUtlStringList::SortFunc);}
    return directories.Count();
}

