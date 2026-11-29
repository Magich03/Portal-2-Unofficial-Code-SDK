//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CSectionBlobRenderer: renders the isosurface of one tile.
//
// $NoKeywords: $
//===========================================================================//

#include "blobulator/light_bucket_implementation/light_csection_blob_renderer.h"
#include "blobulator/light_bucket_implementation/light_cjob_cache.h"
#include "blobulator/light_bucket_implementation/light_cthread_data.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace Blobulator
{
namespace LightBucketImplementation
{

//-----------------------------------------------------------------------------
// LightweightRenderer
//-----------------------------------------------------------------------------
LightweightRenderer::LightweightRenderer()
	: m_bTileMode( true ),
	  m_fCutoffRadius( 0.0f ),
	  m_fCubeWidth( 0.0f ),
	  m_RenderRadius( 0.0f )
{
}

//-----------------------------------------------------------------------------
// Purpose: Derives everything from the cube width, render radius and cutoff
//			radius.
//-----------------------------------------------------------------------------
void LightweightRenderer::RecalculateConstants()
{
	m_fOneOverCubeWidth = 1.0f / m_fCubeWidth;
	m_RenderRadius = MIN( m_RenderRadius, m_fCutoffRadius );
	m_fCutoffRadiusSq = m_fCutoffRadius * m_fCutoffRadius;
	m_nFieldCalcSteps = (int)( m_fCutoffRadius / m_fCubeWidth );
	m_nMarginNCubes = (int)( m_fCutoffRadius / m_fCubeWidth + 0.001f + 1.0f );
	m_fMarginWidth = m_nMarginNCubes * m_fCubeWidth;
	m_fScaler = 1.0f / ( sqrtf( 2.0f ) * m_fCutoffRadius );
	m_fScalerSq = m_fScaler * m_fScaler;
	m_OuterDimensions = NUMBER_OF_CUBES_PER_TILE * m_fCubeWidth;
	m_InnerDimensions = ( NUMBER_OF_CUBES_PER_TILE / 2 - m_nMarginNCubes ) * 2 * m_fCubeWidth;

	// Field of a single particle at the render radius.
	const float r2s = m_RenderRadius * m_RenderRadius * m_fScalerSq;
	m_fThreshold = r2s * r2s - r2s + 0.25f;
	m_fOneOverThreshold = 1.0f / m_fThreshold;
}

//-----------------------------------------------------------------------------
// CSectionBlobRenderer
//-----------------------------------------------------------------------------
CSectionBlobRenderer::CSectionBlobRenderer()
	: m_nNumberOfMatrices( 0 ),
	  m_nNumberOfParticles( 0 ),
	  m_nCurrentCacheSection( 1 ),
	  m_nCurTime( 0 ),
	  m_pJobCaches( NULL ),
	  m_nNumberOfJobsToSpawn( 1 ),
	  m_nSectionsOnStacks( 0 )
{
}

void CSectionBlobRenderer::SetPortalMatrices( const matrix3x4_t *pMatrices, int nNumberOfMatrices )
{
	m_nNumberOfMatrices = MIN( nNumberOfMatrices, (int)MAX_NUMBER_OF_PORTALS );
	for ( int i = 0; i < m_nNumberOfMatrices; ++i )
	{
		m_PortalMatrices[i] = pMatrices[i];
		MatrixInvert( pMatrices[i], m_InvertedPortalMatrices[i] );
	}
}

void CSectionBlobRenderer::BeginFrame( bool bTileMode, CJobCache *pJobCaches, int nNumberOfJobs )
{
	m_bTileMode = bTileMode;
	m_pJobCaches = pJobCaches;
	m_nNumberOfJobsToSpawn = nNumberOfJobs;
}

void CSectionBlobRenderer::BeginTile( const Point3D &center )
{
	m_offset = center;
	RecalculateBoundingBoxes();
	m_nNumberOfParticles = 0;
	m_nCurrentCacheSection = 1;
	memset( m_nSectionIndices, 0, sizeof( m_nSectionIndices ) );
}

//-----------------------------------------------------------------------------
// Purpose: Adds a particle to the tile. Unless forced, only particles strictly
//			inside the outer box are kept.
//-----------------------------------------------------------------------------
void CSectionBlobRenderer::AddParticle( const ImpParticle &particle, bool bForce )
{
	if ( m_nNumberOfParticles >= MAX_NUMBER_OF_PARTICLES_IN_TILE )
		return;

	if ( !bForce && !IsParticleWithinBounds( particle ) )
		return;

	m_Particles[m_nNumberOfParticles++] = particle;
}

void CSectionBlobRenderer::DrawTile()
{
	if ( m_nNumberOfParticles == 0 )
		return;

	++m_nCurTime;
	BuildCache();
	if ( (int)m_AllCorners.size() < m_nCurrentCacheSection * CORNERS_PER_SECTION )
	{
		m_AllCorners.resize( m_nCurrentCacheSection * CORNERS_PER_SECTION );
	}
	SeedSurface();
	StartRenderSlices();
}

void CSectionBlobRenderer::RecalculateBoundingBoxes()
{
	const float fHalfOuter = 0.5f * m_OuterDimensions;
	const float fHalfInner = 0.5f * m_InnerDimensions;
	for ( int i = 0; i < 3; ++i )
	{
		m_OuterBBMins[i] = m_offset[i] - fHalfOuter;
		m_OuterBBMaxs[i] = m_offset[i] + fHalfOuter;
		m_InnerBBMins[i] = m_offset[i] - fHalfInner;
		m_InnerBBMaxs[i] = m_offset[i] + fHalfInner;
	}
}

bool CSectionBlobRenderer::IsParticleWithinBounds( const ImpParticle &particle ) const
{
	for ( int i = 0; i < 3; ++i )
	{
		if ( !( particle.center[i] > m_OuterBBMins[i] && particle.center[i] < m_OuterBBMaxs[i] ) )
			return false;
	}
	return true;
}

CSection *CSectionBlobRenderer::GetSection( int x, int y, int z )
{
	const int sx = x >> 3;
	const int sy = y >> 3;
	const int sz = z >> 3;
	if ( (unsigned)sx >= NUMBER_OF_SECTIONS_PER_AXIS || (unsigned)sy >= NUMBER_OF_SECTIONS_PER_AXIS || (unsigned)sz >= NUMBER_OF_SECTIONS_PER_AXIS )
		return NULL;

	const short nIndex = m_nSectionIndices[sx][sy][sz];
	return nIndex ? &m_CacheSections[nIndex] : NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Adds the particle to every section of the cube range, allocating
//			the sections on the way.
//-----------------------------------------------------------------------------
void CSectionBlobRenderer::FillSections( int nParticle, int nMinX, int nMaxX, int nMinY, int nMaxY, int nMinZ, int nMaxZ )
{
	const int nLast = NUMBER_OF_SECTIONS_PER_AXIS - 1;
	const int nMinSectionX = MAX( 0, nMinX >> 3 ), nMaxSectionX = MIN( nLast, ( nMaxX + 7 ) >> 3 );
	const int nMinSectionY = MAX( 0, nMinY >> 3 ), nMaxSectionY = MIN( nLast, ( nMaxY + 7 ) >> 3 );
	const int nMinSectionZ = MAX( 0, nMinZ >> 3 ), nMaxSectionZ = MIN( nLast, ( nMaxZ + 7 ) >> 3 );

	for ( int sx = nMinSectionX; sx <= nMaxSectionX; ++sx )
	{
		for ( int sy = nMinSectionY; sy <= nMaxSectionY; ++sy )
		{
			for ( int sz = nMinSectionZ; sz <= nMaxSectionZ; ++sz )
			{
				short &nIndex = m_nSectionIndices[sx][sy][sz];
				if ( nIndex == 0 )
				{
					nIndex = (short)m_nCurrentCacheSection++;
					if ( (int)m_CacheSections.size() < m_nCurrentCacheSection )
					{
						m_CacheSections.resize( m_nCurrentCacheSection );
					}

					CSection &newSection = m_CacheSections[nIndex];
					memset( newSection.m_InternalDoneState, 0, sizeof( newSection.m_InternalDoneState ) );
					newSection.m_SeedList.clear();
					newSection.m_nOnAStack = false;
					newSection.m_nX = sx * BUCKETS_PER_SECTION;
					newSection.m_nY = sy * BUCKETS_PER_SECTION;
					newSection.m_nZ = sz * BUCKETS_PER_SECTION;
					newSection.m_nSectionIndex = nIndex;
					newSection.m_nNumberOfParticles = 0;
				}

				CSection &section = m_CacheSections[nIndex];
				if ( section.m_nNumberOfParticles < MAX_NUMBER_OF_PARTICLES_IN_TILE )
				{
					section.m_nParticleIndices[section.m_nNumberOfParticles++] = (unsigned char)nParticle;
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Every section a particle can reach gets the particle.
//-----------------------------------------------------------------------------
void CSectionBlobRenderer::BuildCache()
{
	for ( int i = 0; i < m_nNumberOfParticles; ++i )
	{
		const ImpParticle &particle = m_Particles[i];
		const float fX = ( particle.center[0] - m_OuterBBMins[0] ) / m_fCubeWidth;
		const float fY = ( particle.center[1] - m_OuterBBMins[1] ) / m_fCubeWidth;
		const float fZ = ( particle.center[2] - m_OuterBBMins[2] ) / m_fCubeWidth;
		const float fRadius = ( m_fCutoffRadius * particle.scale ) / m_fCubeWidth;

		const int nMinX = MAX( 1, (int)( fX - fRadius + 1.0f ) );
		const int nMinY = MAX( 1, (int)( fY - fRadius + 1.0f ) );
		const int nMinZ = MAX( 1, (int)( fZ - fRadius + 1.0f ) );
		const int nMaxX = (int)( fX + fRadius );
		const int nMaxY = (int)( fY + fRadius );
		const int nMaxZ = (int)( fZ + fRadius );

		FillSections( i, nMinX - 2, nMaxX < 99 ? nMaxX + 2 : 101,
						 nMinY - 2, nMaxY < 99 ? nMaxY + 2 : 101,
						 nMinZ - 2, nMaxZ < 99 ? nMaxZ + 2 : 101 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if the point is inside the surface. Stops as soon as
//			the field is above the threshold.
//-----------------------------------------------------------------------------
bool CSectionBlobRenderer::CalcSign( const CSection &section, float fX, float fY, float fZ ) const
{
	float fSum = 0.0f;
	for ( int i = 0; i < section.m_nNumberOfParticles; ++i )
	{
		const ImpParticle &particle = m_Particles[section.m_nParticleIndices[i]];
		const float dX = fX - particle.center[0];
		const float dY = fY - particle.center[1];
		const float dZ = fZ - particle.center[2];
		float fDistSq = ( dX * dX + dY * dY + dZ * dZ ) * particle.center[3];
		if ( fDistSq <= m_fCutoffRadiusSq )
		{
			fDistSq *= m_fScalerSq;
			fSum += fDistSq * fDistSq + 0.25f - fDistSq;
			if ( fSum > m_fThreshold )
				return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: The field at a lattice point of a section, from the particles of the
//			section. Each section has its own corners (local 0..8 on each axis).
//-----------------------------------------------------------------------------
CCornerInfo &CSectionBlobRenderer::Calculate( CSection &section, int x, int y, int z )
{
	const int nLocalX = x - section.m_nX;
	const int nLocalY = y - section.m_nY;
	const int nLocalZ = z - section.m_nZ;
	CCornerInfo &corner = m_AllCorners[section.m_nSectionIndex * CORNERS_PER_SECTION +
		( nLocalX * CORNERS_PER_SECTION_AXIS + nLocalY ) * CORNERS_PER_SECTION_AXIS + nLocalZ];
	if ( corner.m_nTime == m_nCurTime )
		return corner;

	corner.m_nTime = m_nCurTime;
	corner.edges[0].nFragment = 0;
	corner.edges[1].nFragment = 0;
	corner.edges[2].nFragment = 0;

	const float fX = x * m_fCubeWidth + m_OuterBBMins[0];
	const float fY = y * m_fCubeWidth + m_OuterBBMins[1];
	const float fZ = z * m_fCubeWidth + m_OuterBBMins[2];
	float fSum[4] = { 0.0f, 0.0f, 0.0f, -m_fThreshold };
	for ( int i = 0; i < section.m_nNumberOfParticles; ++i )
	{
		const ImpParticle &particle = m_Particles[section.m_nParticleIndices[i]];
		const float dX = fX - particle.center[0];
		const float dY = fY - particle.center[1];
		const float dZ = fZ - particle.center[2];
		float fDistSq = ( dX * dX + dY * dY + dZ * dZ ) * particle.center[3];
		if ( fDistSq <= m_fCutoffRadiusSq )
		{
			fDistSq *= m_fScalerSq;
			const float fField = fDistSq * fDistSq - fDistSq + 0.25f;
			fSum[0] += fField * dX;
			fSum[1] += fField * dY;
			fSum[2] += fField * dZ;
			fSum[3] += fField;
		}
	}

	corner.normal[0] = fSum[0];
	corner.normal[1] = fSum[1];
	corner.normal[2] = fSum[2];
	corner.value = fSum[3];
	return corner;
}

void CSectionBlobRenderer::AddSeed( CSection &section, int x, int y, int z )
{
	if ( section.m_SeedList.size() < MAX_NUMBER_OF_SEEDS_IN_SECTION )
	{
		section.m_SeedList.push_back( PackPosition( x, y, z ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Marches from the particle along one axis to the surface.
//			DIRECTION -1 seeds the first point outside, DIRECTION 1 the point
//			before it. Points of empty sections are skipped.
//-----------------------------------------------------------------------------
template < int AXIS, int DIRECTION >
bool CSectionBlobRenderer::Seed( const int *pStart, int nSteps )
{
	const int nAxis1 = ( AXIS + 1 ) % 3;
	const int nAxis2 = ( AXIS + 2 ) % 3;
	int pos[3] = { pStart[0], pStart[1], pStart[2] };
	if ( pos[nAxis1] < 0 || pos[nAxis1] > NUMBER_OF_CUBES_PER_TILE || pos[nAxis2] < 0 || pos[nAxis2] > NUMBER_OF_CUBES_PER_TILE )
		return false;

	int nFrom = pStart[AXIS] + DIRECTION;
	int nTo = pStart[AXIS] + DIRECTION * nSteps;
	if ( DIRECTION < 0 )
	{
		if ( nFrom < 0 )
			return false;
		nFrom = MIN( nFrom, (int)NUMBER_OF_CUBES_PER_TILE );
		nTo = MAX( nTo, 0 );
	}
	else
	{
		if ( nFrom > NUMBER_OF_CUBES_PER_TILE )
			return false;
		nFrom = MAX( nFrom, 0 );
		nTo = MIN( nTo, (int)NUMBER_OF_CUBES_PER_TILE );
	}

	for ( int i = nFrom; i != nTo; i += DIRECTION )
	{
		pos[AXIS] = i;
		CSection *pSection = GetSection( pos[0], pos[1], pos[2] );
		if ( !pSection )
			continue;

		if ( CalcSign( *pSection, pos[0] * m_fCubeWidth + m_OuterBBMins[0], pos[1] * m_fCubeWidth + m_OuterBBMins[1], pos[2] * m_fCubeWidth + m_OuterBBMins[2] ) )
			continue;

		if ( DIRECTION > 0 && i - 1 >= 0 )
		{
			int previous[3] = { pos[0], pos[1], pos[2] };
			previous[AXIS] = i - 1;
			CSection *pPrevious = ( ( ( i - 1 ) >> 3 ) == ( i >> 3 ) ) ? pSection : GetSection( previous[0], previous[1], previous[2] );
			if ( pPrevious )
			{
				AddSeed( *pPrevious, previous[0], previous[1], previous[2] );
				return true;
			}
		}

		AddSeed( *pSection, pos[0], pos[1], pos[2] );
		return true;
	}
	return false;
}

bool CSectionBlobRenderer::SeedSurface( const ImpParticle &particle, bool bForce )
{
	const int start[3] =
	{
		(int)( ( particle.center[0] - m_OuterBBMins[0] ) * m_fOneOverCubeWidth + 0.5f ),
		(int)( ( particle.center[1] - m_OuterBBMins[1] ) * m_fOneOverCubeWidth + 0.5f ),
		(int)( ( particle.center[2] - m_OuterBBMins[2] ) * m_fOneOverCubeWidth + 0.5f )
	};
	const int nSteps = m_nFieldCalcSteps + ( bForce ? 18 : 2 );

	return Seed< 0, -1 >( start, nSteps ) || Seed< 1, -1 >( start, nSteps ) || Seed< 2, -1 >( start, nSteps ) ||
		   Seed< 0, 1 >( start, nSteps ) || Seed< 1, 1 >( start, nSteps ) || Seed< 2, 1 >( start, nSteps );
}

//-----------------------------------------------------------------------------
// Purpose: Seeds the surface from every particle. If no particle found it,
//			tries again further away.
//-----------------------------------------------------------------------------
void CSectionBlobRenderer::SeedSurface()
{
	bool bSeeded = false;
	for ( int i = 0; i < m_nNumberOfParticles; ++i )
	{
		bSeeded |= SeedSurface( m_Particles[i], false );
	}

	if ( !bSeeded )
	{
		for ( int i = 0; i < m_nNumberOfParticles; ++i )
		{
			SeedSurface( m_Particles[i], true );
		}
	}
}

static void ExecuteSectionsJob( void *pContext, int nJobIndex )
{
	static_cast< CSectionBlobRenderer * >( pContext )->ExecuteSections( nJobIndex );
}

//-----------------------------------------------------------------------------
// Purpose: Puts every seeded section on the stack and runs the jobs until no
//			section has seeds left.
//-----------------------------------------------------------------------------
void CSectionBlobRenderer::StartRenderSlices()
{
	m_GlobalSectionStack.clear();
	m_nSectionsOnStacks = 0;
	for ( int i = 1; i < m_nCurrentCacheSection; ++i )
	{
		if ( !m_CacheSections[i].m_SeedList.empty() )
		{
			m_CacheSections[i].m_nOnAStack = true;
			m_GlobalSectionStack.push_back( i );
			++m_nSectionsOnStacks;
		}
	}

	if ( m_nSectionsOnStacks == 0 )
		return;

	g_BlobThreadData.Execute( ExecuteSectionsJob, this, MIN( m_nNumberOfJobsToSpawn, m_nSectionsOnStacks ) );
}

//-----------------------------------------------------------------------------
// Purpose: A job: pops a section and crawls its seeds until it has none left.
//			A section on the stack belongs to the job that popped it.
//-----------------------------------------------------------------------------
void CSectionBlobRenderer::ExecuteSections( int nJobIndex )
{
	CJobCache &jobCache = m_pJobCaches[nJobIndex];
	std::vector< int > seeds;
	for ( ;; )
	{
		int nSectionIndex;
		{
			std::unique_lock< std::mutex > lock( m_StackMutex );
			m_StackEvent.wait( lock, [this] { return !m_GlobalSectionStack.empty() || m_nSectionsOnStacks == 0; } );
			if ( m_GlobalSectionStack.empty() )
				return;

			nSectionIndex = m_GlobalSectionStack.back();
			m_GlobalSectionStack.pop_back();
		}

		CSection &section = m_CacheSections[nSectionIndex];
		for ( ;; )
		{
			{
				std::lock_guard< std::mutex > lock( GetSectionMutex( section ) );
				seeds.swap( section.m_SeedList );
				section.m_SeedList.clear();
				if ( seeds.empty() )
				{
					section.m_nOnAStack = false;
				}
			}

			if ( seeds.empty() )
				break;

			jobCache.RenderSection( *this, section, seeds );
			seeds.clear();
		}

		{
			std::lock_guard< std::mutex > lock( m_StackMutex );
			if ( --m_nSectionsOnStacks == 0 )
			{
				m_StackEvent.notify_all();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: The crawl went through a section face: the cube is seeded in the
//			neighbouring section, which goes on the stack if it isn't yet.
//-----------------------------------------------------------------------------
void CSectionBlobRenderer::CrawlOneSection( CSection &section, int nPackedPosition )
{
	bool bPush = false;
	{
		std::lock_guard< std::mutex > lock( GetSectionMutex( section ) );
		section.m_SeedList.push_back( nPackedPosition );
		if ( !section.m_nOnAStack )
		{
			section.m_nOnAStack = true;
			bPush = true;
		}
	}

	if ( bPush )
	{
		std::lock_guard< std::mutex > lock( m_StackMutex );
		m_GlobalSectionStack.push_back( section.m_nSectionIndex );
		++m_nSectionsOnStacks;
		m_StackEvent.notify_one();
	}
}

} // namespace LightBucketImplementation
} // namespace Blobulator
