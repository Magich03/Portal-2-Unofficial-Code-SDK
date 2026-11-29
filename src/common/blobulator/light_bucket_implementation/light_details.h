//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Light bucket implementation: shared constants.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_DETAILS_H
#define LIGHT_DETAILS_H

#ifdef _WIN32
#pragma once
#endif

namespace Blobulator
{
namespace LightBucketImplementation
{

enum
{
	NUMBER_OF_CUBES_PER_TILE = 100,		// Lattice points 0..100 on each axis of a tile.
	BUCKETS_PER_SECTION = 8,			// A section is 8x8x8 cubes.
	NUMBER_OF_SECTIONS_PER_AXIS = 13,	// 13 * 8 = 104 cubes.
	CORNERS_PER_SECTION_AXIS = BUCKETS_PER_SECTION + 1,
	CORNERS_PER_SECTION = CORNERS_PER_SECTION_AXIS * CORNERS_PER_SECTION_AXIS * CORNERS_PER_SECTION_AXIS,
	MAX_NUMBER_OF_PARTICLES_IN_TILE = 256,
	MAX_NUMBER_OF_SEEDS_IN_SECTION = 64,
	MAX_NUMBER_OF_VERTICES_PER_FRAGMENT = 8000,
	MAX_NUMBER_OF_INDICES_PER_FRAGMENT = 32000,
	MAX_NUMBER_OF_PORTALS = 4,
	MAX_NUMBER_OF_JOBS = 8,
	NUMBER_OF_SECTION_MUTEXES = 64,
};

// Cube position in a tile, as stored in the seed lists.
inline int PackPosition( int x, int y, int z )
{
	return x | ( y << 8 ) | ( z << 16 );
}

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_DETAILS_H
