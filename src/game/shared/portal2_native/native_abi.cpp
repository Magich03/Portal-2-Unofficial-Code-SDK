//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Adapter registry for the PORTAL2_NATIVE interface adapters.
//
//          Adapters are created on first use and kept for the life of the
//          module: they hold no state beyond their target pointer, and an
//          engine object recreated at the same address of the same type keeps
//          working through the existing adapter.
//
//=============================================================================//

#if defined( PORTAL2_NATIVE ) && defined( _WIN32 )

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>

#include "portal2_native/native_abi.h"

// Deliberately avoids tier0/tier1 headers: this file is shared by both DLLs
// and must not depend on the adapted interfaces it supports.
extern "C" __declspec( dllimport ) void Warning( const char *pMsg, ... );

namespace
{
	struct AdapterInfo
	{
		int nType;
		bool bReverse;
		void *pTarget;
	};

	inline uint64_t Key( int nType, bool bReverse, const void *p )
	{
		return ( ( uint64_t )( ( nType << 1 ) | ( bReverse ? 1 : 0 ) ) << 32 ) | ( uint32_t )( uintptr_t )p;
	}

	SRWLOCK s_Lock = SRWLOCK_INIT;

	// Constructed on first use: adapters are requested during static
	// initialisation of other translation units.
	std::unordered_map< uint64_t, void * > &TargetToAdapter()
	{
		static std::unordered_map< uint64_t, void * > s_Map;
		return s_Map;
	}

	std::unordered_map< const void *, AdapterInfo > &AdapterToTarget()
	{
		static std::unordered_map< const void *, AdapterInfo > s_Map;
		return s_Map;
	}
}

void *NativeAdapterFor( int nType, bool bReverse, void *pTarget, NativeMakeAdapterFn fnMake )
{
	const uint64_t key = Key( nType, bReverse, pTarget );
	AcquireSRWLockShared( &s_Lock );
	auto it = TargetToAdapter().find( key );
	void *pAdapter = it != TargetToAdapter().end() ? it->second : NULL;
	ReleaseSRWLockShared( &s_Lock );
	if ( pAdapter )
		return pAdapter;

	AcquireSRWLockExclusive( &s_Lock );
	auto &map = TargetToAdapter();
	it = map.find( key );
	if ( it != map.end() )
	{
		pAdapter = it->second;
	}
	else
	{
		pAdapter = fnMake( pTarget );
		map.emplace( key, pAdapter );
		AdapterToTarget()[ pAdapter ] = AdapterInfo{ nType, bReverse, pTarget };
	}
	ReleaseSRWLockExclusive( &s_Lock );
	return pAdapter;
}

void *NativeAdapterTarget( int nType, bool bReverse, const void *pAdapter )
{
	void *pTarget = NULL;
	AcquireSRWLockShared( &s_Lock );
	auto &map = AdapterToTarget();
	auto it = map.find( pAdapter );
	if ( it != map.end() && it->second.nType == nType && it->second.bReverse == bReverse )
		pTarget = it->second.pTarget;
	ReleaseSRWLockShared( &s_Lock );
	return pTarget;
}

static bool NativeTraceEnabled()
{
	char szValue[ 8 ];
	return GetEnvironmentVariableA( "P2N_TRACE", szValue, sizeof( szValue ) ) > 0 && szValue[ 0 ] == '1';
}

bool g_bNativeTrace = NativeTraceEnabled();

void NativeTraceFirstCall( const char *pName )
{
	char szLine[ 512 ];
	_snprintf_s( szLine, sizeof( szLine ), _TRUNCATE, "[p2n-trace] %u %s\n", GetCurrentThreadId(), pName );
	OutputDebugStringA( szLine );
}

void NativeUnsupported( const char *pName )
{
	static SRWLOCK s_ReportLock = SRWLOCK_INIT;
	static std::unordered_set< std::string > *s_pReported = new std::unordered_set< std::string >;
	AcquireSRWLockExclusive( &s_ReportLock );
	const bool bNew = s_pReported->insert( pName ).second;
	ReleaseSRWLockExclusive( &s_ReportLock );
	if ( bNew )
		Warning( "[portal2_native] %s has no Portal 2 engine equivalent; call ignored.\n", pName );
}


#endif // PORTAL2_NATIVE && _WIN32

bool NativeIsForeignObject( const void *p, const char *pContext, void *pCaller )
{
	if ( !p )
		return true;
	HMODULE hOurs = NULL, hVtable = NULL;
	GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		( LPCSTR )&NativeIsForeignObject, &hOurs );
	const void *pVtable = *( const void *const * )p;
	GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		( LPCSTR )pVtable, &hVtable );
	if ( hVtable != hOurs )
		return true;
	char szLine[ 256 ];
	_snprintf_s( szLine, sizeof( szLine ), _TRUNCATE, "[portal2_native] %s got one of our own objects %p (vtable %+lld in this module), caller %+lld; call skipped\n",
		pContext, p, ( long long )( ( const char * )pVtable - ( const char * )hOurs ), ( long long )( ( const char * )pCaller - ( const char * )hOurs ) );
	OutputDebugStringA( szLine );
	return false;
}

