//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: ImpTiler: splits the particles into tiles.
//
// $NoKeywords: $
//===========================================================================//

#ifndef IMPTILER_H
#define IMPTILER_H

#ifdef _WIN32
#pragma once
#endif

#include "blobulator/implicit/impparticle.h"
#include "blobulator/light_bucket_implementation/light_csection_blob_renderer.h"
#include <vector>

namespace Blobulator
{

struct ImpTile
{
	int x;
	int y;
	int z;
	Point3D center;
	std::vector< const ImpParticle * > particles;
};

//-----------------------------------------------------------------------------
// Tiles have the inner dimension of the renderer and are centered on the
// offset. A particle within the margin of a tile face also goes into the
// neighbouring tile, so the surfaces of the tiles join.
//-----------------------------------------------------------------------------
class ImpTiler
{
public:
	ImpTiler();

	void SetCubeWidth( float fCubeWidth ) { m_Renderer.SetCubeWidth( fCubeWidth ); }
	void SetRenderRadius( float fRenderRadius ) { m_Renderer.SetRenderRadius( fRenderRadius ); }
	void SetCutoffRadius( float fCutoffRadius ) { m_Renderer.SetCutoffRadius( fCutoffRadius ); }
	void SetPortalMatrices( const matrix3x4_t *pMatrices, int nNumberOfMatrices );

	bool beginFrame( const Point3D &offset, bool bTileMode );
	void insertParticle( const ImpParticle *pParticle );
	void drawSurface( LightBucketImplementation::CJobCache *pJobCaches, int nNumberOfJobs );

	int m_nTileIndexToDraw;		// -1 draws all tiles.

private:
	ImpTile *createTile( int x, int y, int z );
	void drawTile( const ImpTile &tile );

	std::vector< ImpTile > m_Tiles;
	int m_nNumberOfTiles;
	Point3D m_Offset;
	float m_RenderDimension;
	float m_fRenderMargin;
	Point3D m_CornerOffset;
	bool m_bTileMode;
	const matrix3x4_t *m_pMatrices;
	int m_nNumberOfMatrices;
	LightBucketImplementation::CSectionBlobRenderer m_Renderer;
};

} // namespace Blobulator

#endif // IMPTILER_H
