//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CCornerInfo: the field at one lattice point.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_CCORNER_INFO_H
#define LIGHT_CCORNER_INFO_H

#ifdef _WIN32
#pragma once
#endif

namespace Blobulator
{
namespace LightBucketImplementation
{

// Vertex already emitted on an edge: fragment and index in the fragment.
struct vbId_t
{
	unsigned int nFragment;
	unsigned short nIndex;
};

// value = sum of the particle fields - threshold (negative is outside).
// normal = sum of field * ( corner - particle ).
// edges = vertices emitted on the +x, +y and +z edges of the corner.
struct CCornerInfo
{
	float normal[3];
	float value;
	vbId_t edges[3];
	unsigned int m_nTime;
};

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_CCORNER_INFO_H
