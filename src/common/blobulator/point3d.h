//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Point3D: 3D position with a fourth component, 16 bytes.
//
// $NoKeywords: $
//===========================================================================//

#ifndef POINT3D_H
#define POINT3D_H

#ifdef _WIN32
#pragma once
#endif

#include "mathlib/vector.h"

// Portal 2 native: in the Blobulator namespace because the Alien Swarm
// particles.lib defines its own, different, global ImpTiler, ImpParticle and
// Point3D.
namespace Blobulator
{

struct Point3D
{
	Point3D() {}
	Point3D( float x, float y, float z, float w = 0.0f )
	{
		p[0] = x;
		p[1] = y;
		p[2] = z;
		p[3] = w;
	}

	Point3D &operator=( const Vector &v )
	{
		p[0] = v.x;
		p[1] = v.y;
		p[2] = v.z;
		p[3] = 0.0f;
		return *this;
	}

	float &operator[]( int i ) { return p[i]; }
	float operator[]( int i ) const { return p[i]; }

	float p[4];
};

} // namespace Blobulator

#endif // POINT3D_H
