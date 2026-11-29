//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Blobulator interface: draws the isosurface of a set of particles.
//
// $NoKeywords: $
//===========================================================================//

#ifndef IBLOB_RENDERER_H
#define IBLOB_RENDERER_H

#ifdef _WIN32
#pragma once
#endif

#include "blobulator/implicit/impparticle.h"

class IMatRenderContext;
class IMaterial;
struct matrix3x4_t;

namespace Blobulator
{

struct BlobRenderInfo_t
{
	float m_flCubeWidth;
	float m_flCutoffRadius;
	float m_flRenderRadius;
	float m_flViewScale;
	int m_nViewID;		// 0 is the main view
};

// Draws the isosurface of the particles with pMaterial. Vertices behind one of
// the portals (portal to world matrices) are flattened onto the portal.
void RenderBlob( bool bUseBlobulator, IMatRenderContext *pRenderContext, IMaterial *pMaterial, const BlobRenderInfo_t &blobRenderInfo,
				 const matrix3x4_t *pPortalMatrices, int nNumberOfMatrices, ImpParticle *pParticles, int nNumberOfParticles );

// Called once per frame by the client.
void FrameUpdate( int nFrame );

// Stops the job threads. Called by the client before it unloads.
void Shutdown();

} // namespace Blobulator

#endif // IBLOB_RENDERER_H
