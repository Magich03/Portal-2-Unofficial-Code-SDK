//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CFragmentInfo: vertices and indices drawn with one dynamic mesh.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_CFRAGMENT_INFO_H
#define LIGHT_CFRAGMENT_INFO_H

#ifdef _WIN32
#pragma once
#endif

#include <vector>

namespace Blobulator
{
namespace LightBucketImplementation
{

struct CFragmentVertex
{
	float position[3];
	float normal[3];
};

struct CFragmentInfo
{
	std::vector< CFragmentVertex > m_Vertices;
	std::vector< unsigned short > m_Indices;
	unsigned int m_nFragmentId;		// Unique, never 0.
};

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_CFRAGMENT_INFO_H
