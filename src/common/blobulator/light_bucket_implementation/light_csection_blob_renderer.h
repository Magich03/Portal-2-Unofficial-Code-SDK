//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CSectionBlobRenderer: renders the isosurface of one tile.
//
// $NoKeywords: $
//===========================================================================//

#ifndef LIGHT_CSECTION_BLOB_RENDERER_H
#define LIGHT_CSECTION_BLOB_RENDERER_H

#ifdef _WIN32
#pragma once
#endif

#include "blobulator/implicit/impparticle.h"
#include "blobulator/light_bucket_implementation/light_details.h"
#include "blobulator/light_bucket_implementation/light_ccorner_info.h"
#include "blobulator/light_bucket_implementation/light_csection.h"
#include "mathlib/mathlib.h"
#include <vector>
#include <mutex>
#include <condition_variable>

namespace Blobulator
{
namespace LightBucketImplementation
{

class CJobCache;

//-----------------------------------------------------------------------------
// Surface parameters. The field of a particle at distance d (scaled by the
// particle) is ( 0.5 - d^2 * scalerSq )^2, from 0.25 at the center to 0 at the
// cutoff radius. The surface is where the sum reaches the field of a single
// particle at the render radius.
//-----------------------------------------------------------------------------
class LightweightRenderer
{
public:
	LightweightRenderer();

	void SetCubeWidth( float fCubeWidth ) { m_fCubeWidth = fCubeWidth; }
	void SetRenderRadius( float fRenderRadius ) { m_RenderRadius = fRenderRadius; }
	void SetCutoffRadius( float fCutoffRadius ) { m_fCutoffRadius = fCutoffRadius; }
	float GetCubeWidth() const { return m_fCubeWidth; }
	float GetMarginWidth() const { return m_fMarginWidth; }
	float GetInnerDimension() const { return m_InnerDimensions; }

	void RecalculateConstants();

	bool m_bTileMode;
	float m_fCutoffRadius;
	float m_fCubeWidth;
	float m_RenderRadius;
	float m_fCutoffRadiusSq;
	float m_fOneOverCubeWidth;
	float m_fScaler;
	float m_fScalerSq;
	float m_fOneOverThreshold;
	int m_nMarginNCubes;		// Cubes of a tile drawn by the neighbouring tiles.
	float m_fMarginWidth;
	int m_nFieldCalcSteps;
	float m_fThreshold;
	float m_OuterDimensions;	// Tile size with the margin.
	float m_InnerDimensions;	// Tile size without the margin.
};

//-----------------------------------------------------------------------------
// The tile is split in sections. Every section a particle reaches gets the
// particle; the surface is seeded from the particles and crawled by the jobs,
// section by section.
//-----------------------------------------------------------------------------
class CSectionBlobRenderer : public LightweightRenderer
{
public:
	CSectionBlobRenderer();

	void SetPortalMatrices( const matrix3x4_t *pMatrices, int nNumberOfMatrices );
	void BeginFrame( bool bTileMode, CJobCache *pJobCaches, int nNumberOfJobs );
	void BeginTile( const Point3D &center );
	void AddParticle( const ImpParticle &particle, bool bForce );
	void DrawTile();

	// Used by the jobs.
	CSection *GetSection( int x, int y, int z );
	CCornerInfo &Calculate( CSection &section, int x, int y, int z );
	void CrawlOneSection( CSection &section, int nPackedPosition );
	void ExecuteSections( int nJobIndex );

	Point3D m_OuterBBMins;
	int m_nNumberOfMatrices;
	matrix3x4_t m_PortalMatrices[MAX_NUMBER_OF_PORTALS];
	matrix3x4_t m_InvertedPortalMatrices[MAX_NUMBER_OF_PORTALS];

private:
	void RecalculateBoundingBoxes();
	bool IsParticleWithinBounds( const ImpParticle &particle ) const;
	void FillSections( int nParticle, int nMinX, int nMaxX, int nMinY, int nMaxY, int nMinZ, int nMaxZ );
	void BuildCache();
	bool CalcSign( const CSection &section, float fX, float fY, float fZ ) const;
	void AddSeed( CSection &section, int x, int y, int z );
	template < int AXIS, int DIRECTION > bool Seed( const int *pStart, int nSteps );
	bool SeedSurface( const ImpParticle &particle, bool bForce );
	void SeedSurface();
	void StartRenderSlices();
	std::mutex &GetSectionMutex( const CSection &section ) { return m_SectionMutexes[section.m_nSectionIndex & ( NUMBER_OF_SECTION_MUTEXES - 1 )]; }

	Point3D m_offset;
	Point3D m_OuterBBMaxs;
	Point3D m_InnerBBMins;
	Point3D m_InnerBBMaxs;
	ImpParticle m_Particles[MAX_NUMBER_OF_PARTICLES_IN_TILE];
	int m_nNumberOfParticles;
	short m_nSectionIndices[NUMBER_OF_SECTIONS_PER_AXIS][NUMBER_OF_SECTIONS_PER_AXIS][NUMBER_OF_SECTIONS_PER_AXIS];	// 0 is s_ZeroSection.
	std::vector< CSection > m_CacheSections;
	int m_nCurrentCacheSection;
	std::vector< CCornerInfo > m_AllCorners;	// CORNERS_PER_SECTION per section.
	unsigned int m_nCurTime;
	CJobCache *m_pJobCaches;
	int m_nNumberOfJobsToSpawn;

	std::mutex m_SectionMutexes[NUMBER_OF_SECTION_MUTEXES];
	std::mutex m_StackMutex;
	std::condition_variable m_StackEvent;
	std::vector< int > m_GlobalSectionStack;
	int m_nSectionsOnStacks;		// On the stack or being crawled. Guarded by m_StackMutex.
};

} // namespace LightBucketImplementation
} // namespace Blobulator

#endif // LIGHT_CSECTION_BLOB_RENDERER_H
