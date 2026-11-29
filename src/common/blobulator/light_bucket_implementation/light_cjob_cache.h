//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CJobCache: the surface crawl of one job and its output fragments.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_CJOB_CACHE_H
#define LIGHT_CJOB_CACHE_H

#ifdef _WIN32
#pragma once
#endif

#include "blobulator/light_bucket_implementation/light_ccorner_info.h"
#include "blobulator/light_bucket_implementation/light_cfragment_info.h"
#include "blobulator/light_bucket_implementation/light_csection.h"
#include <vector>

namespace Blobulator
{
namespace LightBucketImplementation
{

class CSectionBlobRenderer;

class CJobCache
{
public:
	CJobCache();

	void BeginFrame();

	// Crawls the cubes the surface goes through, from the seeds, and
	// polygonizes them.
	void RenderSection( CSectionBlobRenderer &renderer, CSection &section, const std::vector< int > &seeds );

	int GetNumberOfFragments() const { return m_nCurrentFragmentIndex; }
	const CFragmentInfo &GetFragment( int nIndex ) const { return m_AllFragmentsInfos[nIndex]; }

private:
	CFragmentInfo &GetCurrentFragment();
	void SwapFragments();
	void PolygonizeCube( const CSectionBlobRenderer &renderer, int x, int y, int z, CCornerInfo **ppCorners, int nCubeIndex );

	std::vector< CFragmentInfo > m_AllFragmentsInfos;
	int m_nCurrentFragmentIndex;
	std::vector< int > m_Stack;
};

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_CJOB_CACHE_H
