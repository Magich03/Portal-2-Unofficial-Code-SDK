//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: ImpParticle: one particle of the implicit surface.
//
// $NoKeywords: $
//===========================================================================//

#ifndef IMPPARTICLE_H
#define IMPPARTICLE_H

#ifdef _WIN32
#pragma once
#endif

#include "blobulator/point3d.h"
#include "tier1/utlvector.h"

namespace Blobulator
{

struct ImpParticle
{
	// center[3] is 1 / scale^2: the field is evaluated at d^2 * center[3].
	Point3D center;
	float scale;
	float pad1;
	float pad2;
	float pad3;

	// Scales the field of the particle (radius scale). Particles are never
	// grown past their normal size.
	void setFieldScale( float fScale )
	{
		scale = fScale;
		if ( fScale > 1.0f )
		{
			center[3] = 1.0f;
		}
		else if ( fScale > 0.0f )
		{
			center[3] = ( 1.0f / fScale ) * ( 1.0f / fScale );
		}
		else
		{
			center[3] = 999999.9f;
		}
	}
};

typedef CUtlVector< ImpParticle > ImpParticleList;

} // namespace Blobulator

#endif // IMPPARTICLE_H
