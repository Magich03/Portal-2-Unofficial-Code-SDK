//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CFragmentedVertexBuffer: draws the fragments of the jobs.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_CFRAGMENTED_VERTEX_BUFFER_H
#define LIGHT_CFRAGMENTED_VERTEX_BUFFER_H

#ifdef _WIN32
#pragma once
#endif

class IMatRenderContext;

namespace Blobulator
{
namespace LightBucketImplementation
{

class CJobCache;

class CFragmentedVertexBuffer
{
public:
	// One dynamic mesh per fragment, position and normal only.
	static void DrawFragments( IMatRenderContext *pRenderContext, const CJobCache &jobCache );
};

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_CFRAGMENTED_VERTEX_BUFFER_H
