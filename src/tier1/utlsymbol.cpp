//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Defines a symbol table
//
// $Header: $
// $NoKeywords: $
//=============================================================================//

#pragma warning (disable:4514)

#include "utlsymbol.h"
#include "tier1/generichash.h"
#include "tier1/strtools.h"
#include <algorithm>
#include "tier0/threadtools.h"
#include "tier0/memdbgon.h"
#include "stringpool.h"

// Ensure that everybody has the right compiler version installed. The version
// number can be obtained by looking at the compiler output when you type 'cl'
// and removing the last two digits and the periods: 16.00.40219.01 becomes 160040219
#ifdef _MSC_FULL_VER
	#if _MSC_FULL_VER > 160000000
		// VS 2010
		#if _MSC_FULL_VER < 160040219
			#error You must install VS 2010 SP1
		#endif
	#else
		// VS 2005
		#if _MSC_FULL_VER < 140050727
			#error You must install VS 2005 SP1
		#endif
	#endif
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define INVALID_STRING_INDEX CStringPoolIndex( 0xFFFF, 0xFFFF )

#define MIN_STRING_POOL_SIZE	2048

//-----------------------------------------------------------------------------
// globals
//-----------------------------------------------------------------------------

CUtlSymbolTableMT* CUtlSymbol::s_pSymbolTable = 0; 
bool CUtlSymbol::s_bAllowStaticSymbolTable = true;


//-----------------------------------------------------------------------------
// symbol methods
//-----------------------------------------------------------------------------

void CUtlSymbol::Initialize()
{
	// If this assert fails, then the module that this call is in has chosen to disallow
	// use of the static symbol table. Usually, it's to prevent confusion because it's easy
	// to accidentally use the global symbol table when you really want to use a specific one.
	Assert( s_bAllowStaticSymbolTable );

	// necessary to allow us to create global symbols
	static bool symbolsInitialized = false;
	if (!symbolsInitialized)
	{
		s_pSymbolTable = new CUtlSymbolTableMT;
		symbolsInitialized = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Singleton to delete table on exit from module
//-----------------------------------------------------------------------------
class CCleanupUtlSymbolTable
{
public:
	~CCleanupUtlSymbolTable()
	{
		delete CUtlSymbol::s_pSymbolTable;
		CUtlSymbol::s_pSymbolTable = NULL;
	}
};

static CCleanupUtlSymbolTable g_CleanupSymbolTable;

CUtlSymbolTableMT* CUtlSymbol::CurrTable()
{
	Initialize();
	return s_pSymbolTable; 
}


//-----------------------------------------------------------------------------
// string->symbol->string
//-----------------------------------------------------------------------------

CUtlSymbol::CUtlSymbol( const char* pStr )
{
	m_Id = CurrTable()->AddString( pStr );
}

const char* CUtlSymbol::String( ) const
{
	return CurrTable()->String(m_Id);
}

void CUtlSymbol::DisableStaticSymbolTable()
{
	s_bAllowStaticSymbolTable = false;
}

//-----------------------------------------------------------------------------
// checks if the symbol matches a string
//-----------------------------------------------------------------------------

bool CUtlSymbol::operator==( const char* pStr ) const
{
	if (m_Id == UTL_INVAL_SYMBOL) 
		return false;
	return strcmp( String(), pStr ) == 0;
}



//-----------------------------------------------------------------------------
// symbol table stuff
//-----------------------------------------------------------------------------

inline const char* CUtlSymbolTable::StringFromIndex( const CStringPoolIndex &index ) const
{
	Assert( index.m_iPool < m_StringPools.Count() );
	Assert( index.m_iOffset < m_StringPools[index.m_iPool]->m_TotalLen );

	return DecoratedStringFromIndex(index) + sizeof(hashDecoration_t);
}


const char* CUtlSymbolTable::DecoratedStringFromIndex(const CStringPoolIndex& index) const
{
    return &m_StringPools[index.m_iPool]->m_Data[index.m_iOffset];
}

bool CUtlSymbolTable::CLess::operator()(const CStringPoolIndex& left, const CStringPoolIndex& right) const
{
    const CUtlSymbolTable* table = reinterpret_cast<const CUtlSymbolTable*>(
        reinterpret_cast<const byte*>(this) - offsetof(CTree, m_LessFunc) - offsetof(CUtlSymbolTable, m_Lookup));
    const bool searchLeft = left == INVALID_STRING_INDEX;
    const bool searchRight = right == INVALID_STRING_INDEX;
    hashDecoration_t hashLeft = table->m_nUserSearchStringHash;
    hashDecoration_t hashRight = table->m_nUserSearchStringHash;
    if (!searchLeft) memcpy(&hashLeft, table->DecoratedStringFromIndex(left), sizeof(hashLeft));
    if (!searchRight) memcpy(&hashRight, table->DecoratedStringFromIndex(right), sizeof(hashRight));
    if (hashLeft != hashRight) return hashLeft < hashRight;
    const char* a = searchLeft ? table->m_pUserSearchString : table->StringFromIndex(left);
    const char* b = searchRight ? table->m_pUserSearchString : table->StringFromIndex(right);
    return (table->m_bInsensitive ? V_stricmp(a, b) : V_strcmp(a, b)) < 0;
}

//-----------------------------------------------------------------------------
// constructor, destructor
//-----------------------------------------------------------------------------
CUtlSymbolTable::CUtlSymbolTable( int growSize, int initSize, bool caseInsensitive ) : 
	m_Lookup( growSize, initSize ), m_bInsensitive( caseInsensitive ), m_StringPools( 8 )
{
}

CUtlSymbolTable::~CUtlSymbolTable()
{
	// Release the stringpool string data
	RemoveAll();
}


CUtlSymbol CUtlSymbolTable::Find( const char* pString ) const
{	
	if (!pString)
		return CUtlSymbol();
	
	// Store a special context used to help with insertion
	m_pUserSearchString = pString;
	m_nUserSearchStringHash = static_cast<hashDecoration_t>(m_bInsensitive ? HashStringCaseless(pString) : HashString(pString));
	
	// Passing this special invalid symbol makes the comparison function
	// use the string passed in the context
	UtlSymId_t idx = m_Lookup.Find( INVALID_STRING_INDEX );

#ifdef _DEBUG
	m_pUserSearchString = NULL;
#endif

	return CUtlSymbol( idx );
}


int CUtlSymbolTable::FindPoolWithSpace( int len )	const
{
	for ( int i=0; i < m_StringPools.Count(); i++ )
	{
		StringPool_t *pPool = m_StringPools[i];

		if ( (pPool->m_TotalLen - pPool->m_SpaceUsed) >= len )
		{
			return i;
		}
	}

	return -1;
}


//-----------------------------------------------------------------------------
// Finds and/or creates a symbol based on the string
//-----------------------------------------------------------------------------

CUtlSymbol CUtlSymbolTable::AddString( const char* pString )
{
	if (!pString) 
		return CUtlSymbol( UTL_INVAL_SYMBOL );

	CUtlSymbol id = Find( pString );
	
	if (id.IsValid())
		return id;

	int len = V_strlen(pString) + 1;
	int storedLen = AlignValue(len + int(sizeof(hashDecoration_t)), 2);

	// Find a pool with space for this string, or allocate a new one.
	int iPool = FindPoolWithSpace( storedLen );
	if ( iPool == -1 )
	{
		// Add a new pool.
		int newPoolSize = std::max(storedLen + int(sizeof(StringPool_t)), MIN_STRING_POOL_SIZE);
		StringPool_t *pPool = (StringPool_t*)malloc(newPoolSize);
		pPool->m_TotalLen = newPoolSize - sizeof(StringPool_t);
		pPool->m_SpaceUsed = 0;
		iPool = m_StringPools.AddToTail( pPool );
	}

	// Copy the string in.
	StringPool_t *pPool = m_StringPools[iPool];
	Assert( pPool->m_SpaceUsed < 0xFFFF );	// This should never happen, because if we had a string > 64k, it
											// would have been given its entire own pool.
	
	unsigned short iStringOffset = pPool->m_SpaceUsed;

	hashDecoration_t hash = static_cast<hashDecoration_t>(m_bInsensitive ? HashStringCaseless(pString) : HashString(pString));
	memcpy(&pPool->m_Data[pPool->m_SpaceUsed], &hash, sizeof(hash));
	memcpy(&pPool->m_Data[pPool->m_SpaceUsed + sizeof(hash)], pString, len);
	pPool->m_SpaceUsed += storedLen;

	// didn't find, insert the string into the vector.
	CStringPoolIndex index;
	index.m_iPool = iPool;
	index.m_iOffset = iStringOffset;

	UtlSymId_t idx = m_Lookup.Insert( index );
	return CUtlSymbol( idx );
}


//-----------------------------------------------------------------------------
// Look up the string associated with a particular symbol
//-----------------------------------------------------------------------------

const char* CUtlSymbolTable::String( CUtlSymbol id ) const
{
	if (!id.IsValid()) 
		return "";
	
	Assert( m_Lookup.IsValidIndex((UtlSymId_t)id) );
	return StringFromIndex( m_Lookup[id] );
}


//-----------------------------------------------------------------------------
// Remove all symbols in the table.
//-----------------------------------------------------------------------------

void CUtlSymbolTable::RemoveAll()
{
	m_Lookup.Purge();
	
	for ( int i=0; i < m_StringPools.Count(); i++ )
		free( m_StringPools[i] );

	m_StringPools.RemoveAll();
}



