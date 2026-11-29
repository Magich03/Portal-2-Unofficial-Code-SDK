//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: KeyValues memory compatibility for the PORTAL2_NATIVE target.
//
//          Portal 2's KeyValues is 36 bytes: the 32-byte Alien Swarm layout
//          (used by the prebuilt tier1.lib) plus m_pExpressionGetSymbolProc.
//          KeyValues objects cross the engine boundary in both directions,
//          and engine code reads that trailing pointer when it parses into an
//          object we allocated. Every KeyValues allocation goes through
//          KeyValuesSystem(), so this module defines KeyValuesSystem() itself
//          (the native vstdlib.lib omits it) and hands out zeroed blocks of
//          at least the Portal 2 size.
//
//=============================================================================//

#if defined( PORTAL2_NATIVE ) && defined( _WIN32 )

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

// Keep the header's dllimport declaration out of the way of the definition below.
#define KeyValuesSystem KeyValuesSystem_DllImport
#include "vstdlib/IKeyValuesSystem.h"
#undef KeyValuesSystem

namespace
{
	const int PORTAL2_SIZEOF_KEYVALUES = 36;

	class CNativeKeyValuesSystem : public IKeyValuesSystem
	{
	public:
		explicit CNativeKeyValuesSystem( IKeyValuesSystem *pEngine ) : m_pEngine( pEngine ) {}

		virtual void RegisterSizeofKeyValues( int size )
		{
			m_pEngine->RegisterSizeofKeyValues( size < PORTAL2_SIZEOF_KEYVALUES ? PORTAL2_SIZEOF_KEYVALUES : size );
		}

		virtual void *AllocKeyValuesMemory( int size )
		{
			if ( size < PORTAL2_SIZEOF_KEYVALUES )
				size = PORTAL2_SIZEOF_KEYVALUES;
			void *pMem = m_pEngine->AllocKeyValuesMemory( size );
			if ( pMem )
				memset( pMem, 0, size );
			return pMem;
		}

		virtual void FreeKeyValuesMemory( void *pMem ) { m_pEngine->FreeKeyValuesMemory( pMem ); }
		virtual HKeySymbol GetSymbolForString( const char *name, bool bCreate ) { return m_pEngine->GetSymbolForString( name, bCreate ); }
		virtual const char *GetStringForSymbol( HKeySymbol symbol ) { return m_pEngine->GetStringForSymbol( symbol ); }
		virtual void AddKeyValuesToMemoryLeakList( void *pMem, HKeySymbol name ) { m_pEngine->AddKeyValuesToMemoryLeakList( pMem, name ); }
		virtual void RemoveKeyValuesFromMemoryLeakList( void *pMem ) { m_pEngine->RemoveKeyValuesFromMemoryLeakList( pMem ); }
		virtual void SetKeyValuesExpressionSymbol( const char *name, bool bValue ) { m_pEngine->SetKeyValuesExpressionSymbol( name, bValue ); }
		virtual bool GetKeyValuesExpressionSymbol( const char *name ) { return m_pEngine->GetKeyValuesExpressionSymbol( name ); }
		virtual HKeySymbol GetSymbolForStringCaseSensitive( HKeySymbol &hCaseInsensitiveSymbol, const char *name, bool bCreate )
		{
			return m_pEngine->GetSymbolForStringCaseSensitive( hCaseInsensitiveSymbol, name, bCreate );
		}

	private:
		IKeyValuesSystem *m_pEngine;
	};
}

// Bound by both this module's code and tier1.lib (LNK4217) in place of the
// vstdlib.dll import. The IKeyValuesSystem vtable is identical in Portal 2.
extern "C" IKeyValuesSystem *KeyValuesSystem()
{
	static CNativeKeyValuesSystem *s_pSystem = NULL;
	if ( !s_pSystem )
	{
		typedef IKeyValuesSystem *( *KeyValuesSystemFn )();
		HMODULE hVStdLib = GetModuleHandleA( "vstdlib.dll" );
		KeyValuesSystemFn fn = hVStdLib ? ( KeyValuesSystemFn )GetProcAddress( hVStdLib, "KeyValuesSystem" ) : NULL;
		if ( !fn )
			return NULL;
		// Racing first calls each build an identical wrapper; one is leaked.
		s_pSystem = new CNativeKeyValuesSystem( fn() );
	}
	return s_pSystem;
}

#endif // PORTAL2_NATIVE && _WIN32
