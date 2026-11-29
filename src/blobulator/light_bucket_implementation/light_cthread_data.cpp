//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Job threads of the blobulator.
//
// $NoKeywords: $
//===========================================================================//

#include "blobulator/light_bucket_implementation/light_cthread_data.h"
#include "basetypes.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace Blobulator
{
namespace LightBucketImplementation
{

CThreadData g_BlobThreadData;

CThreadData::CThreadData()
	: m_nNumberOfThreads( 0 ),
	  m_nGeneration( 0 ),
	  m_nNumberOfJobs( 0 ),
	  m_nRunningJobs( 0 ),
	  m_bStop( false ),
	  m_pfnJob( NULL ),
	  m_pContext( NULL )
{
}

CThreadData::~CThreadData()
{
	// Shutdown() joined them already; a joinable std::thread must not be destroyed.
	for ( int i = 0; i < m_nNumberOfThreads; ++i )
	{
		if ( m_Threads[i].joinable() )
		{
			m_Threads[i].detach();
		}
	}
}

int CThreadData::Execute( JobFunction_t pfnJob, void *pContext, int nNumberOfJobs )
{
	nNumberOfJobs = clamp( nNumberOfJobs, 1, (int)MAX_NUMBER_OF_JOBS );
	StartThreads( nNumberOfJobs - 1 );
	nNumberOfJobs = MIN( nNumberOfJobs, m_nNumberOfThreads + 1 );

	if ( nNumberOfJobs > 1 )
	{
		std::unique_lock< std::mutex > lock( m_Mutex );
		m_pfnJob = pfnJob;
		m_pContext = pContext;
		m_nNumberOfJobs = nNumberOfJobs - 1;
		m_nRunningJobs = nNumberOfJobs - 1;
		++m_nGeneration;
		m_WakeEvent.notify_all();
	}

	pfnJob( pContext, 0 );

	if ( nNumberOfJobs > 1 )
	{
		std::unique_lock< std::mutex > lock( m_Mutex );
		m_DoneEvent.wait( lock, [this] { return m_nRunningJobs == 0; } );
	}
	return nNumberOfJobs;
}

void CThreadData::Shutdown()
{
	{
		std::unique_lock< std::mutex > lock( m_Mutex );
		m_bStop = true;
		m_WakeEvent.notify_all();
	}

	for ( int i = 0; i < m_nNumberOfThreads; ++i )
	{
		if ( m_Threads[i].joinable() )
		{
			m_Threads[i].join();
		}
	}
	m_nNumberOfThreads = 0;
	m_bStop = false;
}

void CThreadData::StartThreads( int nNumberOfThreads )
{
	nNumberOfThreads = MIN( nNumberOfThreads, (int)MAX_NUMBER_OF_JOBS - 1 );
	while ( m_nNumberOfThreads < nNumberOfThreads )
	{
		// The thread starts from the current generation, so it runs the next job.
		const int nJobIndex = m_nNumberOfThreads + 1;
		const unsigned int nGeneration = m_nGeneration;
		m_Threads[m_nNumberOfThreads] = std::thread( [this, nJobIndex, nGeneration] { ThreadMain( nJobIndex, nGeneration ); } );
		++m_nNumberOfThreads;
	}
}

void CThreadData::ThreadMain( int nJobIndex, unsigned int nGenerationSeen )
{
	for ( ;; )
	{
		JobFunction_t pfnJob;
		void *pContext;
		{
			std::unique_lock< std::mutex > lock( m_Mutex );
			m_WakeEvent.wait( lock, [&] { return m_bStop || m_nGeneration != nGenerationSeen; } );
			if ( m_bStop )
				return;

			nGenerationSeen = m_nGeneration;
			if ( nJobIndex > m_nNumberOfJobs )
				continue;

			pfnJob = m_pfnJob;
			pContext = m_pContext;
		}

		pfnJob( pContext, nJobIndex );

		{
			std::unique_lock< std::mutex > lock( m_Mutex );
			if ( --m_nRunningJobs == 0 )
			{
				m_DoneEvent.notify_all();
			}
		}
	}
}

} // namespace LightBucketImplementation
} // namespace Blobulator
