//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CFragmentedVertexBuffer: draws the fragments of the jobs.
//
// $NoKeywords: $
//===========================================================================//

#include "blobulator/light_bucket_implementation/light_cfragmented_vertex_buffer.h"
#include "blobulator/light_bucket_implementation/light_cjob_cache.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imesh.h"
#include "tier0/dbg.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace Blobulator
{
namespace LightBucketImplementation
{

void CFragmentedVertexBuffer::DrawFragments( IMatRenderContext *pRenderContext, const CJobCache &jobCache )
{
	for ( int nFragment = 0; nFragment < jobCache.GetNumberOfFragments(); ++nFragment )
	{
		const CFragmentInfo &fragment = jobCache.GetFragment( nFragment );
		const int nVertices = (int)fragment.m_Vertices.size();
		const int nIndices = (int)fragment.m_Indices.size();
		if ( nVertices == 0 || nIndices == 0 )
			continue;

		// Unbuffered: each fragment is drawn at once, so the next lock starts empty.
		IMesh *pMesh = pRenderContext->GetDynamicMesh( false );
		int nMaxVertices = 0;
		int nMaxIndices = 0;
		pRenderContext->GetMaxToRender( pMesh, true, &nMaxVertices, &nMaxIndices );
		if ( nVertices > nMaxVertices || nIndices > nMaxIndices )
		{
			static int s_nWarnings = 0;
			if ( s_nWarnings++ < 5 )
			{
				Warning( "Blobulator: fragment of %d vertices / %d indices exceeds the dynamic mesh (%d / %d)\n", nVertices, nIndices, nMaxVertices, nMaxIndices );
			}
			continue;
		}

		CMeshBuilder meshBuilder;
		meshBuilder.Begin( pMesh, MATERIAL_TRIANGLES, nVertices, nIndices );
		if ( !meshBuilder.Position() )
		{
			// The lock failed: End() must not be called.
			static int s_nWarnings = 0;
			if ( s_nWarnings++ < 5 )
			{
				Warning( "Blobulator: dynamic mesh lock failed (%d vertices, %d indices)\n", nVertices, nIndices );
			}
			return;
		}

		for ( int i = 0; i < nVertices; ++i )
		{
			meshBuilder.Position3fv( fragment.m_Vertices[i].position );
			meshBuilder.Normal3fv( fragment.m_Vertices[i].normal );
			meshBuilder.AdvanceVertex();
		}
		for ( int i = 0; i < nIndices; ++i )
		{
			meshBuilder.FastIndex( fragment.m_Indices[i] );
		}
		meshBuilder.End();
		pMesh->Draw();
	}
}

} // namespace LightBucketImplementation
} // namespace Blobulator
