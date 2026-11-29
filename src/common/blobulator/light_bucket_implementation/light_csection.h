//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CSection: 8x8x8 cubes of a tile.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_CSECTION_H
#define LIGHT_CSECTION_H

#ifdef _WIN32
#pragma once
#endif

#include "blobulator/light_bucket_implementation/light_details.h"
#include <vector>

namespace Blobulator
{
namespace LightBucketImplementation
{

// The particles reaching the section, the seeds waiting to be crawled and the
// cubes already crawled. A section on a stack belongs to the job crawling it.
struct CSection
{
	unsigned char m_InternalDoneState[BUCKETS_PER_SECTION][BUCKETS_PER_SECTION];	// [x & 7][y & 7], bit z & 7.
	std::vector< int > m_SeedList;		// Guarded by the section mutex.
	bool m_nOnAStack;					// Guarded by the section mutex.
	int m_nX;							// Origin in cubes (multiple of 8).
	int m_nY;
	int m_nZ;
	short m_nSectionIndex;
	short m_nNumberOfParticles;
	unsigned char m_nParticleIndices[MAX_NUMBER_OF_PARTICLES_IN_TILE];
};

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_CSECTION_H
