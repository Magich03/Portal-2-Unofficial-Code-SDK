//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: ImpTiler: splits the particles into tiles.
//
// $NoKeywords: $
//===========================================================================//

#include "blobulator/implicit/imptiler.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace Blobulator
{

using namespace LightBucketImplementation;

ImpTiler::ImpTiler()
	: m_nTileIndexToDraw( -1 ),
	  m_nNumberOfTiles( 0 ),
	  m_RenderDimension( 0.0f ),
	  m_fRenderMargin( 0.0f ),
	  m_bTileMode( true ),
	  m_pMatrices( NULL ),
	  m_nNumberOfMatrices( 0 )
{
}

void ImpTiler::SetPortalMatrices( const matrix3x4_t *pMatrices, int nNumberOfMatrices )
{
	m_pMatrices = pMatrices;
	m_nNumberOfMatrices = nNumberOfMatrices;
}

//-----------------------------------------------------------------------------
// Purpose: Starts a frame with the tiles centered on the offset. Returns false
//			if the cutoff radius leaves no room inside the tiles.
//-----------------------------------------------------------------------------
bool ImpTiler::beginFrame( const Point3D &offset, bool bTileMode )
{
	m_Renderer.RecalculateConstants();
	if ( m_Renderer.GetInnerDimension() <= 0.0f )
		return false;

	m_Offset = offset;
	m_bTileMode = bTileMode;
	m_RenderDimension = m_Renderer.GetInnerDimension();
	m_fRenderMargin = m_Renderer.GetMarginWidth();
	for ( int i = 0; i < 3; ++i )
	{
		m_CornerOffset[i] = m_Offset[i] - 0.5f * m_RenderDimension;
	}
	m_CornerOffset[3] = 0.0f;
	m_nNumberOfTiles = 0;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Adds the particle to its tile, and to the neighbouring tiles when it
//			is within the margin of a tile face.
//-----------------------------------------------------------------------------
void ImpTiler::insertParticle( const ImpParticle *pParticle )
{
	int nTile[3];
	bool bLow[3];
	bool bHigh[3];
	for ( int i = 0; i < 3; ++i )
	{
		const float fValue = pParticle->center[i];
		nTile[i] = (int)( ( fValue - m_CornerOffset[i] ) / m_RenderDimension );
		const float fTileMin = nTile[i] * m_RenderDimension + m_CornerOffset[i];
		bLow[i] = fValue <= m_fRenderMargin + fTileMin;
		bHigh[i] = ( fTileMin + m_RenderDimension ) - m_fRenderMargin <= fValue;
	}

	for ( int dx = -1; dx <= 1; ++dx )
	{
		if ( ( dx < 0 && !bLow[0] ) || ( dx > 0 && !bHigh[0] ) )
			continue;

		for ( int dy = -1; dy <= 1; ++dy )
		{
			if ( ( dy < 0 && !bLow[1] ) || ( dy > 0 && !bHigh[1] ) )
				continue;

			for ( int dz = -1; dz <= 1; ++dz )
			{
				if ( ( dz < 0 && !bLow[2] ) || ( dz > 0 && !bHigh[2] ) )
					continue;

				createTile( nTile[0] + dx, nTile[1] + dy, nTile[2] + dz )->particles.push_back( pParticle );
			}
		}
	}
}

void ImpTiler::drawSurface( CJobCache *pJobCaches, int nNumberOfJobs )
{
	m_Renderer.SetPortalMatrices( m_pMatrices, m_nNumberOfMatrices );
	m_Renderer.BeginFrame( m_bTileMode, pJobCaches, nNumberOfJobs );
	for ( int i = 0; i < m_nNumberOfTiles; ++i )
	{
		if ( m_nTileIndexToDraw == -1 || m_nTileIndexToDraw == i )
		{
			drawTile( m_Tiles[i] );
		}
	}
}

ImpTile *ImpTiler::createTile( int x, int y, int z )
{
	for ( int i = 0; i < m_nNumberOfTiles; ++i )
	{
		if ( m_Tiles[i].x == x && m_Tiles[i].y == y && m_Tiles[i].z == z )
			return &m_Tiles[i];
	}

	if ( m_nNumberOfTiles == (int)m_Tiles.size() )
	{
		m_Tiles.push_back( ImpTile() );
	}

	ImpTile &tile = m_Tiles[m_nNumberOfTiles++];
	tile.x = x;
	tile.y = y;
	tile.z = z;
	tile.center = Point3D( m_Offset[0] + x * m_RenderDimension, m_Offset[1] + y * m_RenderDimension, m_Offset[2] + z * m_RenderDimension, m_CornerOffset[3] );
	tile.particles.clear();
	return &tile;
}

void ImpTiler::drawTile( const ImpTile &tile )
{
	m_Renderer.BeginTile( tile.center );
	for ( int i = 0; i < (int)tile.particles.size(); ++i )
	{
		m_Renderer.AddParticle( *tile.particles[i], false );
	}
	m_Renderer.DrawTile();
}

} // namespace Blobulator
