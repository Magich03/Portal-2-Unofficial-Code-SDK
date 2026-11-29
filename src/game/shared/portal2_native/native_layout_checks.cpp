//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Compile-time checks that structures shared with the Portal 2 engine
//          DLLs have the engine's layout.
//
//          The linked PDBs cannot always show our own layout: when a legacy
//          static archive defines a type with the same name, the linker keeps
//          the archive's type record. These assertions check the layout our
//          code is actually compiled with.
//
//=============================================================================//

#if defined( PORTAL2_NATIVE ) && defined( _WIN32 )

#include "tier0/platform.h"
#include "tier0/threadtools.h"
#include "vstdlib/jobthread.h"
#include "datacache/idatacache.h"
#include "datacache/imdlcache.h"

#include <cstddef>

// tier0's constructors write m_bCreatedHandle at +4 (retail tier0.dll,
// CThreadSyncObject::CThreadSyncObject and CThreadEvent::CThreadEvent( bool )).
static_assert( sizeof( CThreadSyncObject ) == 8, "CThreadSyncObject must match Portal 2 tier0" );
static_assert( sizeof( CThreadEvent ) == 8, "CThreadEvent must match Portal 2 tier0" );
static_assert( sizeof( CThreadSemaphore ) == 8, "CThreadSemaphore must match Portal 2 tier0" );

// Portal 2 development PDB: CThreadRWLock 36 bytes, events at 8 and 16.
static_assert( sizeof( CThreadRWLock ) == 36, "CThreadRWLock must match Portal 2 tier0" );

// Portal 2 tier0: 16-bit readers + writing flag, then the writer thread id.
static_assert( sizeof( CThreadSpinRWLock ) == 8, "CThreadSpinRWLock must match Portal 2 tier0" );

// Portal 2 development PDB: CJob 48 bytes, m_CompleteEvent at 40.
static_assert( sizeof( CJob ) == 48, "CJob must match the Portal 2 job layout" );

// Interfaces whose objects our code only passes by pointer get no complete
// definition in our debug info, so the linked PDB shows the legacy archives'
// definitions instead and the adapter generator reads their old layouts. These
// calls (never executed) make the compiler emit our definitions.
void NativeLayoutTypeAnchors( IDataCacheClient &dataCacheClient, IMDLCacheNotify &mdlCacheNotify, CJob &job )
{
	DataCacheNotification_t notification = {};
	dataCacheClient.HandleCacheNotification( notification );
	mdlCacheNotify.OnDataLoaded( MDLCACHE_STUDIOHDR, 0 );
	job.Execute();
}

#endif // PORTAL2_NATIVE && _WIN32
