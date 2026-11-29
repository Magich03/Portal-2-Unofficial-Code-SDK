//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Job threads of the blobulator.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_CTHREAD_DATA_H
#define LIGHT_CTHREAD_DATA_H

#ifdef _WIN32
#pragma once
#endif

#include "blobulator/light_bucket_implementation/light_details.h"
#include <thread>
#include <mutex>
#include <condition_variable>

namespace Blobulator
{
namespace LightBucketImplementation
{

class CThreadData
{
public:
	typedef void ( *JobFunction_t )( void *pContext, int nJobIndex );

	CThreadData();
	~CThreadData();

	// Calls pfnJob( pContext, 0 ) on the calling thread and pfnJob( pContext, 1..n-1 )
	// on the job threads, and returns when all calls are done.
	int Execute( JobFunction_t pfnJob, void *pContext, int nNumberOfJobs );

	void Shutdown();

private:
	void StartThreads( int nNumberOfThreads );
	void ThreadMain( int nJobIndex, unsigned int nGenerationSeen );

	std::thread m_Threads[MAX_NUMBER_OF_JOBS];
	int m_nNumberOfThreads;
	std::mutex m_Mutex;
	std::condition_variable m_WakeEvent;
	std::condition_variable m_DoneEvent;
	unsigned int m_nGeneration;
	int m_nNumberOfJobs;
	int m_nRunningJobs;
	bool m_bStop;
	JobFunction_t m_pfnJob;
	void *m_pContext;
};

extern CThreadData g_BlobThreadData;

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_CTHREAD_DATA_H
