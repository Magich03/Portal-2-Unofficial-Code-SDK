//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CJobCache: the surface crawl of one job and its output fragments.
//
// $NoKeywords: $
//===========================================================================//

#include "blobulator/light_bucket_implementation/light_cjob_cache.h"
#include "blobulator/light_bucket_implementation/light_csection_blob_renderer.h"
#include "../implicit/impconsttable_winding_ccw2_tris.h"
#include <atomic>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace Blobulator
{
namespace LightBucketImplementation
{

// Edge: corner caching the vertex, other corner, axis.
static const int s_EdgeCorners[12][3] =
{
	{ 0, 1, 2 }, { 0, 2, 1 }, { 1, 3, 1 }, { 2, 3, 2 },
	{ 0, 4, 0 }, { 1, 5, 0 }, { 2, 6, 0 }, { 3, 7, 0 },
	{ 4, 5, 2 }, { 4, 6, 1 }, { 5, 7, 1 }, { 6, 7, 2 },
};

static std::atomic< unsigned int > s_nNextFragmentId( 1 );

CJobCache::CJobCache()
	: m_nCurrentFragmentIndex( 0 )
{
}

void CJobCache::BeginFrame()
{
	m_nCurrentFragmentIndex = 0;
}

CFragmentInfo &CJobCache::GetCurrentFragment()
{
	if ( m_nCurrentFragmentIndex == 0 )
	{
		SwapFragments();
	}
	return m_AllFragmentsInfos[m_nCurrentFragmentIndex - 1];
}

//-----------------------------------------------------------------------------
// Purpose: Starts a new fragment. The vertex ids cached on the corners refer to
//			the previous fragment from now on.
//-----------------------------------------------------------------------------
void CJobCache::SwapFragments()
{
	if ( m_nCurrentFragmentIndex == (int)m_AllFragmentsInfos.size() )
	{
		m_AllFragmentsInfos.push_back( CFragmentInfo() );
	}

	CFragmentInfo &fragment = m_AllFragmentsInfos[m_nCurrentFragmentIndex++];
	fragment.m_Vertices.clear();
	fragment.m_Indices.clear();
	fragment.m_nFragmentId = s_nNextFragmentId.fetch_add( 1 );
}

//-----------------------------------------------------------------------------
// Purpose: Crawls the cubes the surface goes through, from the seeds, and
//			polygonizes them. Crossing a section face seeds the neighbouring
//			section.
//-----------------------------------------------------------------------------
void CJobCache::RenderSection( CSectionBlobRenderer &renderer, CSection &section, const std::vector< int > &seeds )
{
	m_Stack.clear();
	for ( int i = 0; i < (int)seeds.size(); ++i )
	{
		const int nPosition = seeds[i];
		unsigned char &nDone = section.m_InternalDoneState[nPosition & 7][( nPosition >> 8 ) & 7];
		const unsigned char nBit = (unsigned char)( 1 << ( ( nPosition >> 16 ) & 7 ) );
		if ( !( nDone & nBit ) )
		{
			nDone |= nBit;
			m_Stack.push_back( nPosition );
		}
	}

	const int nSectionX = section.m_nX >> 3;
	const int nSectionY = section.m_nY >> 3;
	const int nSectionZ = section.m_nZ >> 3;
	while ( !m_Stack.empty() )
	{
		const int nPosition = m_Stack.back();
		m_Stack.pop_back();
		const int x = nPosition & 0xff;
		const int y = ( nPosition >> 8 ) & 0xff;
		const int z = ( nPosition >> 16 ) & 0xff;

		CCornerInfo *pCorners[8];
		int nCubeIndex = 0;
		for ( int k = 0; k < 8; ++k )
		{
			pCorners[k] = &renderer.Calculate( section, x + ( k >> 2 ), y + ( ( k >> 1 ) & 1 ), z + ( k & 1 ) );
			if ( pCorners[k]->value < 0.0f )
			{
				nCubeIndex |= 1 << k;
			}
		}

		// Crawl to the neighbours the surface goes into.
		const unsigned char nFaces = g_CubeFaces[nCubeIndex];
		for ( int nFace = 0; nFace < 6; ++nFace )
		{
			if ( !( nFaces & ( 1 << nFace ) ) )
				continue;

			int neighbour[3] = { x, y, z };
			neighbour[nFace >> 1] += ( nFace & 1 ) ? 1 : -1;
			if ( neighbour[nFace >> 1] < 0 )
				continue;

			const int nNeighbourPosition = PackPosition( neighbour[0], neighbour[1], neighbour[2] );
			if ( ( neighbour[0] >> 3 ) == nSectionX && ( neighbour[1] >> 3 ) == nSectionY && ( neighbour[2] >> 3 ) == nSectionZ )
			{
				unsigned char &nDone = section.m_InternalDoneState[neighbour[0] & 7][neighbour[1] & 7];
				const unsigned char nBit = (unsigned char)( 1 << ( neighbour[2] & 7 ) );
				if ( !( nDone & nBit ) )
				{
					nDone |= nBit;
					m_Stack.push_back( nNeighbourPosition );
				}
			}
			else if ( CSection *pNeighbourSection = renderer.GetSection( neighbour[0], neighbour[1], neighbour[2] ) )
			{
				renderer.CrawlOneSection( *pNeighbourSection, nNeighbourPosition );
			}
		}

		// In tile mode, the margin is drawn by the neighbouring tiles.
		if ( renderer.m_bTileMode )
		{
			const int nMin = renderer.m_nMarginNCubes;
			const int nMax = NUMBER_OF_CUBES_PER_TILE - renderer.m_nMarginNCubes;
			if ( x < nMin || x >= nMax || y < nMin || y >= nMax || z < nMin || z >= nMax )
				continue;
		}

		PolygonizeCube( renderer, x, y, z, pCorners, nCubeIndex );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Emits the triangles of a cube. A vertex is placed on the edge where
//			the field crosses the threshold, with the interpolated normal; the
//			vertices are shared through the corners.
//-----------------------------------------------------------------------------
void CJobCache::PolygonizeCube( const CSectionBlobRenderer &renderer, int x, int y, int z, CCornerInfo **ppCorners, int nCubeIndex )
{
	const signed char *pEdges = g_CubeTriangles[nCubeIndex];
	if ( pEdges[0] < 0 )
		return;

	CFragmentInfo *pFragment = &GetCurrentFragment();
	if ( (int)pFragment->m_Vertices.size() + 12 > MAX_NUMBER_OF_VERTICES_PER_FRAGMENT ||
		 (int)pFragment->m_Indices.size() + 15 > MAX_NUMBER_OF_INDICES_PER_FRAGMENT )
	{
		SwapFragments();
		pFragment = &GetCurrentFragment();
	}

	const unsigned int nFragmentId = pFragment->m_nFragmentId;
	const float fCubeWidth = renderer.m_fCubeWidth;

	for ( ; *pEdges >= 0; ++pEdges )
	{
		const int *pEdge = s_EdgeCorners[*pEdges];
		CCornerInfo &corner0 = *ppCorners[pEdge[0]];
		const CCornerInfo &corner1 = *ppCorners[pEdge[1]];
		const int nAxis = pEdge[2];

		vbId_t &vbId = corner0.edges[nAxis];
		if ( vbId.nFragment == nFragmentId )
		{
			pFragment->m_Indices.push_back( vbId.nIndex );
			continue;
		}
		vbId.nFragment = nFragmentId;
		vbId.nIndex = (unsigned short)pFragment->m_Vertices.size();
		pFragment->m_Indices.push_back( vbId.nIndex );

		const float t = corner0.value / ( corner0.value - corner1.value );
		Vector vecPosition( ( x + ( pEdge[0] >> 2 ) ) * fCubeWidth + renderer.m_OuterBBMins[0],
							( y + ( ( pEdge[0] >> 1 ) & 1 ) ) * fCubeWidth + renderer.m_OuterBBMins[1],
							( z + ( pEdge[0] & 1 ) ) * fCubeWidth + renderer.m_OuterBBMins[2] );
		vecPosition[nAxis] += t * fCubeWidth;

		Vector vecNormal;
		for ( int i = 0; i < 3; ++i )
		{
			vecNormal[i] = corner1.normal[i] * t + ( 1.0f - t ) * corner0.normal[i];
		}
		const float fLengthSq = vecNormal.LengthSqr();
		vecNormal *= ( fLengthSq > 0.0f ) ? 1.0f / sqrtf( fLengthSq ) : 0.0f;

		// Vertices behind a portal are flattened onto it. In portal space the
		// box behind the portal is x [-128, 0], y [-80, 80], z [-112, 112].
		Vector vecOutput = vecPosition;
		for ( int i = 0; i < renderer.m_nNumberOfMatrices; ++i )
		{
			Vector vecLocal;
			VectorTransform( vecPosition, renderer.m_InvertedPortalMatrices[i], vecLocal );
			if ( vecLocal.x <= 0.0f && vecLocal.x >= -128.0f &&
				 vecLocal.y <= 80.0f && vecLocal.y >= -80.0f &&
				 vecLocal.z <= 112.0f && vecLocal.z >= -112.0f )
			{
				VectorTransform( Vector( 0.0f, vecLocal.y, vecLocal.z ), renderer.m_PortalMatrices[i], vecOutput );
			}
		}

		CFragmentVertex vertex;
		vertex.position[0] = vecOutput.x;
		vertex.position[1] = vecOutput.y;
		vertex.position[2] = vecOutput.z;
		vertex.normal[0] = vecNormal.x;
		vertex.normal[1] = vecNormal.y;
		vertex.normal[2] = vecNormal.z;
		pFragment->m_Vertices.push_back( vertex );
	}
}

} // namespace LightBucketImplementation
} // namespace Blobulator
