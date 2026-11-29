//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Runtime support for the PORTAL2_NATIVE interface adapters.
//
//          The game DLLs are compiled against Alien Swarm interface headers;
//          the retail Portal 2 engine implements the same interface names with
//          different vtables. Generated adapters (native_adapters_*.cpp)
//          translate between the two:
//
//            forward adapter  - derives from the Alien Swarm interface and
//                               calls the Portal 2 object by vtable slot.
//            reverse adapter  - presents the Portal 2 vtable to the engine and
//                               calls our Alien Swarm implementation.
//
//          NativeFromEngine() is applied to every adapted pointer the engine
//          hands us, NativeToEngine() to every adapted pointer we hand it.
//
//=============================================================================//

#ifndef PORTAL2_NATIVE_ABI_H
#define PORTAL2_NATIVE_ABI_H
#pragma once

#ifdef PORTAL2_NATIVE

#include <string.h>
#include <stdarg.h>
#include <intrin.h>	// _ReturnAddress in adapter bodies

// Calls slot nSlot of an object's primary vtable with the thiscall convention
// (or cdecl for variadic signatures) without needing a declaration of the
// Portal 2 class. Member function pointers of a __single_inheritance class are
// plain code pointers in MSVC, so a vtable entry can be stored into one.
class __single_inheritance CNativeAny;
class CNativeAny {};

template < typename MFP >
inline MFP NativeVFunc( const void *pObject, int nSlot )
{
	static_assert( sizeof( MFP ) == sizeof( void * ), "member pointer must be a code pointer" );
	void *pCode = ( *( void *const *const * )pObject )[ nSlot ];
	MFP fn;
	memcpy( &fn, &pCode, sizeof( fn ) );
	return fn;
}

// Identity wrapper so any return type (function pointers, templates with
// commas) can be named in a declaration or macro argument.
template < typename T > struct NativeId { typedef T type; };

// NATIVE_VCALL( pObj, slot, ReturnType, (ParamTypes) )( args )
#define NATIVE_VCALL( pObj, nSlot, Ret, Params ) \
	( ( ( CNativeAny * )( pObj ) )->*NativeVFunc< Ret ( CNativeAny::* ) Params >( ( pObj ), ( nSlot ) ) )

// Pointer to a Portal 2 subobject at a byte offset from the complete object.
inline void *NativeSub( void *p, int nOffset ) { return ( char * )p + nOffset; }
inline void *NativeSub( const void *p, int nOffset ) { return ( char * )p + nOffset; }

//-----------------------------------------------------------------------------
// Adapter registry. Adapter type ids are generated (NATIVE_TYPE_*).
//-----------------------------------------------------------------------------
typedef void *( *NativeMakeAdapterFn )( void *pTarget );

// Returns the adapter for pTarget of the given type, creating it on first use.
void *NativeAdapterFor( int nType, bool bReverse, void *pTarget, NativeMakeAdapterFn fnMake );
// If pAdapter is an adapter of the given type and direction, returns its target.
void *NativeAdapterTarget( int nType, bool bReverse, const void *pAdapter );

// Reports a call that has no Portal 2 equivalent (once per name).
void NativeUnsupported( const char *pName );

// First-call tracing of every adapter method, enabled by the environment
// variable P2N_TRACE=1; reported through OutputDebugString.
extern bool g_bNativeTrace;
void NativeTraceFirstCall( const char *pName );
#define NATIVE_TRACE( name ) \
	do { static bool s_bNativeTraced = false; \
		if ( g_bNativeTrace && !s_bNativeTraced ) { s_bNativeTraced = true; NativeTraceFirstCall( name ); } } while ( 0 )

template < class T > struct NativeTraits;	// specialised by the generated code

// The engine handed us p (a Portal 2 object, or one of our reverse adapters).
template < class T >
inline T *NativeFromEngine( T *p )
{
	if ( !p )
		return 0;
	if ( void *pOurs = NativeAdapterTarget( NativeTraits< T >::Type, true, p ) )
		return ( T * )pOurs;
	if ( !NativeTraits< T >::MakeForward )
		return p;
	return ( T * )NativeAdapterFor( NativeTraits< T >::Type, false, ( void * )p, NativeTraits< T >::MakeForward );
}

template < class T >
inline T &NativeFromEngine( T &r ) { return *NativeFromEngine( &r ); }

// We hand p (our object, or one of our forward adapters) to the engine.
template < class T >
inline T *NativeToEngine( T *p )
{
	if ( !p )
		return 0;
	if ( void *pNative = NativeAdapterTarget( NativeTraits< T >::Type, false, p ) )
		return ( T * )pNative;
	if ( !NativeTraits< T >::MakeReverse )
		return p;
	return ( T * )NativeAdapterFor( NativeTraits< T >::Type, true, ( void * )p, NativeTraits< T >::MakeReverse );
}

template < class T >
inline T &NativeToEngine( T &r ) { return *NativeToEngine( &r ); }

template < class T >
inline const T *NativeFromEngine( const T *p ) { return NativeFromEngine( const_cast< T * >( p ) ); }
template < class T >
inline const T *NativeToEngine( const T *p ) { return NativeToEngine( const_cast< T * >( p ) ); }

//-----------------------------------------------------------------------------
// Helpers for hand-written adapter bodies (tools/adapter_manual.py).
//-----------------------------------------------------------------------------

// For engine-owned pointers embedded in client-built draw packets.
class ITexture;
ITexture *NativeTextureToEngine( ITexture *pTexture );

// Engine interface factory that maps Alien Swarm version names to Portal 2
// ones and returns forward adapters.
typedef void *( *NativeCreateInterfaceFn )( const char *pName, int *pReturnCode );
NativeCreateInterfaceFn NativeWrapFactory( NativeCreateInterfaceFn fnEngine );

// A factory handed to an engine object (IAppSystem::Connect and the like) must
// be the engine's own: engine code cannot use our Alien Swarm-ABI adapters.
NativeCreateInterfaceFn NativeEngineFactory( NativeCreateInterfaceFn fn );

// True when p looks like an engine object: its vtable is not in this module.
// Guards engine calls that must never receive one of our own objects.
bool NativeIsForeignObject( const void *p, const char *pContext, void *pCaller );

// Replaces this module's exported interfaces with reverse adapters.
void NativeInstallExportAdapters();

#endif // PORTAL2_NATIVE
#endif // PORTAL2_NATIVE_ABI_H
