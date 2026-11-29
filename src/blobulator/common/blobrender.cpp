//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Blobulator: draws the isosurface of a set of particles.
//
// $NoKeywords: $
//===========================================================================//

#include "blobulator/iblob_renderer.h"
#include "blobulator/implicit/imptiler.h"
#include "blobulator/light_bucket_implementation/light_cjob_cache.h"
#include "blobulator/light_bucket_implementation/light_cthread_data.h"
#include "blobulator/light_bucket_implementation/light_cfragmented_vertex_buffer.h"
#include "materialsystem/imaterialsystem.h"
#include "tier1/convar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar r_paintblob_draw_isosurface( "r_paintblob_draw_isosurface", "1", FCVAR_NONE, "Draws the surface as an isosurface" );
ConVar r_paintblob_blr_scale( "r_paintblob_blr_scale", "1.0", FCVAR_NONE, "Scale all surface rendering parameters." );
ConVar r_paintblob_highres_cube( "r_paintblob_highres_cube", "0.8", FCVAR_NONE, "Set cubewidth (coarseness of the mesh)" );
ConVar r_paintblob_mainview_highres( "r_paintblob_mainview_highres", "1", FCVAR_NONE, "If 1, make the main view high resolution. Set to 0 to make the main view low resolution." );
ConVar r_paintblob_otherviews_highres( "r_paintblob_otherviews_highres", "0", FCVAR_NONE, "If 0, all other views are low resolution. Set to 1 to make other views high resolution." );
ConVar r_paintblob_only_mainview_displayed( "r_paintblob_only_mainview_displayed", "0", FCVAR_NONE, "If 0, other views are displayed (portal, shadow, reflection, ...). Note that shadows are disabled on game consoles. Set to 1 to only display the main view." );
ConVar r_paintblob_debug_draw_margin( "r_paintblob_debug_draw_margin", "0", FCVAR_NONE, "If tiler is disabled, whether to draw the margin." );
ConVar r_paintblob_tile_index_to_draw( "r_paintblob_tile_index_to_draw", "-1", FCVAR_NONE, "-1 to display all tiles. Otherwise the index of the tile to draw." );
ConVar r_paintblob_max_number_of_threads( "r_paintblob_max_number_of_threads", "4", FCVAR_NONE, "Indicates the maximum number of threads that will be spawn for the blob." );

using namespace Blobulator::LightBucketImplementation;

namespace Blobulator
{

static int s_nCurrentFrame = 0;

//-----------------------------------------------------------------------------
// The surface polygonized for a frame. Other views of the same frame drawing
// the same particles at the same resolution draw it again.
//-----------------------------------------------------------------------------
struct CDrawInfo
{
	CDrawInfo() : m_nFrame( -1 ), m_nParticlesHash( 0 ), m_fCubeWidth( 0.0f ) {}

	int m_nFrame;
	unsigned int m_nParticlesHash;
	float m_fCubeWidth;
	CJobCache m_JobCaches[MAX_NUMBER_OF_JOBS];
};

static unsigned int HashParticles( const ImpParticle *pParticles, int nNumberOfParticles, const matrix3x4_t *pPortalMatrices, int nNumberOfMatrices )
{
	unsigned int nHash = 2166136261u;
	for ( int i = 0; i < nNumberOfParticles; ++i )
	{
		// Center and scale only, the pads are never set.
		const unsigned char *pBytes = (const unsigned char *)&pParticles[i];
		for ( int j = 0; j < (int)( sizeof( Point3D ) + sizeof( float ) ); ++j )
		{
			nHash = ( nHash ^ pBytes[j] ) * 16777619u;
		}
	}

	const unsigned char *pBytes = (const unsigned char *)pPortalMatrices;
	for ( int i = 0; i < nNumberOfMatrices * (int)sizeof( matrix3x4_t ); ++i )
	{
		nHash = ( nHash ^ pBytes[i] ) * 16777619u;
	}
	return ( nHash ^ (unsigned int)nNumberOfParticles ) * 16777619u;
}

static CDrawInfo &FindDrawInfo( unsigned int nParticlesHash, float fCubeWidth )
{
	const int NUMBER_OF_DRAW_INFOS = 32;
	static CDrawInfo s_DrawInfos[NUMBER_OF_DRAW_INFOS];

	int nOldest = 0;
	for ( int i = 0; i < NUMBER_OF_DRAW_INFOS; ++i )
	{
		CDrawInfo &drawInfo = s_DrawInfos[i];
		if ( drawInfo.m_nFrame == s_nCurrentFrame && drawInfo.m_nParticlesHash == nParticlesHash && drawInfo.m_fCubeWidth == fCubeWidth )
			return drawInfo;

		if ( drawInfo.m_nFrame < s_DrawInfos[nOldest].m_nFrame )
		{
			nOldest = i;
		}
	}

	CDrawInfo &drawInfo = s_DrawInfos[nOldest];
	drawInfo.m_nFrame = -1;
	drawInfo.m_nParticlesHash = nParticlesHash;
	drawInfo.m_fCubeWidth = fCubeWidth;
	return drawInfo;
}

//-----------------------------------------------------------------------------
// Purpose: Average position of the particles. The tiles are centered on it.
//-----------------------------------------------------------------------------
static void CalculateCenter( Point3D &center, const ImpParticle *pParticles, int nNumberOfParticles )
{
	center = Point3D( 0.0f, 0.0f, 0.0f, 0.0f );
	for ( int i = 0; i < nNumberOfParticles; ++i )
	{
		for ( int j = 0; j < 4; ++j )
		{
			center[j] += pParticles[i].center[j];
		}
	}

	for ( int j = 0; j < 4; ++j )
	{
		center[j] /= nNumberOfParticles;
	}
}

//-----------------------------------------------------------------------------
// Purpose: The surface is in world space: identity model matrix.
//-----------------------------------------------------------------------------
static void SetupRenderContext( IMatRenderContext *pRenderContext, IMaterial *pMaterial )
{
	pRenderContext->MatrixMode( MATERIAL_MODEL );
	pRenderContext->PushMatrix();
	pRenderContext->Bind( pMaterial );
	pRenderContext->LoadIdentity();
}

static void Paintblob_DrawIsoSurface( IMatRenderContext *pRenderContext, IMaterial *pMaterial, const BlobRenderInfo_t &blobRenderInfo,
									  const matrix3x4_t *pPortalMatrices, int nNumberOfMatrices, ImpParticle *pParticles, int nNumberOfParticles )
{
	// The main view is high resolution, the other views are 2.5 times coarser.
	bool bHighRes;
	if ( blobRenderInfo.m_nViewID == 0 )
	{
		bHighRes = r_paintblob_mainview_highres.GetBool();
	}
	else
	{
		if ( r_paintblob_only_mainview_displayed.GetBool() )
			return;

		bHighRes = r_paintblob_otherviews_highres.GetBool();
	}

	const float fResolution = bHighRes ? r_paintblob_highres_cube.GetFloat() : 2.5f * r_paintblob_highres_cube.GetFloat();
	const float fScale = blobRenderInfo.m_flCubeWidth * r_paintblob_blr_scale.GetFloat();
	const float fCubeWidth = fScale * blobRenderInfo.m_flViewScale * fResolution;
	if ( fCubeWidth <= 0.0f )
		return;

	nNumberOfMatrices = MIN( nNumberOfMatrices, (int)MAX_NUMBER_OF_PORTALS );
	CDrawInfo &drawInfo = FindDrawInfo( HashParticles( pParticles, nNumberOfParticles, pPortalMatrices, nNumberOfMatrices ), fCubeWidth );
	if ( drawInfo.m_nFrame != s_nCurrentFrame )
	{
		drawInfo.m_nFrame = s_nCurrentFrame;
		for ( int i = 0; i < MAX_NUMBER_OF_JOBS; ++i )
		{
			drawInfo.m_JobCaches[i].BeginFrame();
		}

		Point3D center;
		CalculateCenter( center, pParticles, nNumberOfParticles );

		static ImpTiler s_Tiler;
		s_Tiler.SetCubeWidth( fCubeWidth );
		s_Tiler.SetRenderRadius( fScale * blobRenderInfo.m_flRenderRadius );
		s_Tiler.SetCutoffRadius( fScale * blobRenderInfo.m_flCutoffRadius );
		s_Tiler.SetPortalMatrices( pPortalMatrices, nNumberOfMatrices );
		s_Tiler.m_nTileIndexToDraw = r_paintblob_tile_index_to_draw.GetInt();
		if ( s_Tiler.beginFrame( center, !r_paintblob_debug_draw_margin.GetBool() ) )
		{
			for ( int i = 0; i < nNumberOfParticles; ++i )
			{
				s_Tiler.insertParticle( &pParticles[i] );
			}
			s_Tiler.drawSurface( drawInfo.m_JobCaches, clamp( r_paintblob_max_number_of_threads.GetInt(), 1, (int)MAX_NUMBER_OF_JOBS ) );
		}
	}

	SetupRenderContext( pRenderContext, pMaterial );
	for ( int i = 0; i < MAX_NUMBER_OF_JOBS; ++i )
	{
		CFragmentedVertexBuffer::DrawFragments( pRenderContext, drawInfo.m_JobCaches[i] );
	}
	pRenderContext->MatrixMode( MATERIAL_MODEL );
	pRenderContext->PopMatrix();
}

void RenderBlob( bool bUseBlobulator, IMatRenderContext *pRenderContext, IMaterial *pMaterial, const BlobRenderInfo_t &blobRenderInfo,
				 const matrix3x4_t *pPortalMatrices, int nNumberOfMatrices, ImpParticle *pParticles, int nNumberOfParticles )
{
	// Without the blobulator, the blobs are drawn as spheres by the game.
	if ( !bUseBlobulator || !r_paintblob_draw_isosurface.GetBool() )
		return;

	if ( !pMaterial || nNumberOfParticles <= 0 )
		return;

	Paintblob_DrawIsoSurface( pRenderContext, pMaterial, blobRenderInfo, pPortalMatrices, nNumberOfMatrices, pParticles, nNumberOfParticles );
}

void FrameUpdate( int nFrame )
{
	s_nCurrentFrame = nFrame;
}

void Shutdown()
{
	g_BlobThreadData.Shutdown();
}

} // namespace Blobulator
