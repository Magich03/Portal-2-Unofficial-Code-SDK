#pragma once

#include "particles/particles.h"

// Shared by world collision constraints and collection collision caches.
// Layout verified against the Portal 2 development PDB.
struct CWorldCollideContextData
{
    FourVectors m_TraceStartPnt[41];
    FourVectors m_TraceEndPnt[41];
    FourVectors m_PointOnPlane[41];
    FourVectors m_PlaneNormal[41];
    int m_nActivePlanes;
    int m_nNumFixedPlanes;
    float m_flLastUpdateTime;
    Vector m_vecLastUpdateOrigin;
    bool m_bPlaneActive[41];

    void SetBaseTrace(int index, const Vector &origin, const Vector &displacement,
        int collisionGroup, bool keepMiss);
    void CalculatePlanes(CParticleCollection *particles, int mode, int collisionGroup,
        const Vector *offset, float movementTolerance);
};

static_assert(sizeof(CWorldCollideContextData) == 7952, "Portal 2 collision cache layout");

struct ParticleWorldIntersection
{
    fltx4 fraction;
    fltx4 remaining;
    FourVectors normal;
};

// Development WorldIntersectT: cached planes or individual engine traces.
void ParticleWorldIntersect(ParticleWorldIntersection &result, const FourVectors &start,
    const FourVectors &end, int collisionGroup, unsigned int mask,
    const CWorldCollideContextData *cache, unsigned int activeLanes);

void ParticleWorldIntersectCached(ParticleWorldIntersection &result, const FourVectors &start,
    const FourVectors &end, int collisionGroup, unsigned int mask, int mode,
    const CWorldCollideContextData *cache, const fltx4 &activeLanes, float traceTolerance);

void ParticleWorldCollisionResponse(FourVectors &position, FourVectors &previous,
    const FourVectors &direction, const ParticleWorldIntersection &hit,
    const fltx4 &collidingLanes, float bounce, float slide);
