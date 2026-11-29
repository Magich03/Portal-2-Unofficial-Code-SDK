#include "particle_world_collision.h"
#include "trace.h"
#include <cmath>
#include <cfloat>

void ParticleWorldCollisionResponse(FourVectors &position, FourVectors &previous,
    const FourVectors &direction, const ParticleWorldIntersection &hit,
    const fltx4 &collidingLanes, float bounce, float slide)
{
    FourVectors delta, resolved;
    delta.x=SubSIMD(position.x,previous.x);
    delta.y=SubSIMD(position.y,previous.y);
    delta.z=SubSIMD(position.z,previous.z);
    resolved.x=AddSIMD(MulSIMD(delta.x,hit.fraction),previous.x);
    resolved.y=AddSIMD(MulSIMD(delta.y,hit.fraction),previous.y);
    resolved.z=AddSIMD(MulSIMD(delta.z,hit.fraction),previous.z);
    if (bounce != 0.0f || slide != 0.0f)
    {
        const fltx4 dot=AddSIMD(AddSIMD(MulSIMD(hit.normal.x,direction.x),
            MulSIMD(hit.normal.y,direction.y)),MulSIMD(hit.normal.z,direction.z));
        const fltx4 twiceDot=AddSIMD(dot,dot), bounceScale=ReplicateX4(bounce);
        FourVectors reflected;
        reflected.x=MulSIMD(SubSIMD(direction.x,MulSIMD(hit.normal.x,twiceDot)),bounceScale);
        reflected.y=MulSIMD(SubSIMD(direction.y,MulSIMD(hit.normal.y,twiceDot)),bounceScale);
        reflected.z=MulSIMD(SubSIMD(direction.z,MulSIMD(hit.normal.z,twiceDot)),bounceScale);
        resolved.x=AddSIMD(MulSIMD(reflected.x,hit.remaining),resolved.x);
        resolved.y=AddSIMD(MulSIMD(reflected.y,hit.remaining),resolved.y);
        resolved.z=AddSIMD(MulSIMD(reflected.z,hit.remaining),resolved.z);
        const fltx4 motionDot=AddSIMD(AddSIMD(MulSIMD(hit.normal.y,delta.y),
            MulSIMD(hit.normal.x,delta.x)),MulSIMD(hit.normal.z,delta.z));
        const fltx4 slideScale=ReplicateX4(slide);
        FourVectors tangent;
        tangent.x=MulSIMD(SubSIMD(delta.x,MulSIMD(hit.normal.x,motionDot)),slideScale);
        tangent.y=MulSIMD(SubSIMD(delta.y,MulSIMD(hit.normal.y,motionDot)),slideScale);
        tangent.z=MulSIMD(SubSIMD(delta.z,MulSIMD(hit.normal.z,motionDot)),slideScale);
        resolved.x=AddSIMD(MulSIMD(tangent.x,hit.remaining),resolved.x);
        resolved.y=AddSIMD(MulSIMD(tangent.y,hit.remaining),resolved.y);
        resolved.z=AddSIMD(MulSIMD(tangent.z,hit.remaining),resolved.z);
        previous.x=MaskedAssign(collidingLanes,SubSIMD(resolved.x,AddSIMD(tangent.x,reflected.x)),previous.x);
        previous.y=MaskedAssign(collidingLanes,SubSIMD(resolved.y,AddSIMD(tangent.y,reflected.y)),previous.y);
        previous.z=MaskedAssign(collidingLanes,SubSIMD(resolved.z,AddSIMD(tangent.z,reflected.z)),previous.z);
    }
    position.x=MaskedAssign(collidingLanes,resolved.x,position.x);
    position.y=MaskedAssign(collidingLanes,resolved.y,position.y);
    position.z=MaskedAssign(collidingLanes,resolved.z,position.z);
}

namespace
{
fltx4 DistanceToTrace(const FourVectors &point, const FourVectors &start,
    const FourVectors &end, bool reverseXY)
{
    const fltx4 x = SubSIMD(end.x, start.x), y = SubSIMD(end.y, start.y), z = SubSIMD(end.z, start.z);
    const fltx4 px = SubSIMD(point.x, start.x), py = SubSIMD(point.y, start.y), pz = SubSIMD(point.z, start.z);
    const fltx4 xx = MulSIMD(x,x), yy = MulSIMD(y,y);
    const fltx4 length = AddSIMD(reverseXY ? AddSIMD(yy,xx) : AddSIMD(xx,yy), MulSIMD(z,z));
    const fltx4 dx = MulSIMD(px,x), dy = MulSIMD(py,y);
    const fltx4 dot = AddSIMD(reverseXY ? AddSIMD(dy,dx) : AddSIMD(dx,dy), MulSIMD(pz,z));
    const fltx4 t = MaxSIMD(MinSIMD(MulSIMD(dot, ReciprocalSIMD(length)), Four_Ones), Four_Zeros);
    const fltx4 rx = SubSIMD(MulSIMD(x,t),px), ry = SubSIMD(MulSIMD(y,t),py), rz = SubSIMD(MulSIMD(z,t),pz);
    return AddSIMD(AddSIMD(MulSIMD(rz,rz),MulSIMD(ry,ry)),MulSIMD(rx,rx));
}
}

void ParticleWorldIntersectCached(ParticleWorldIntersection &result, const FourVectors &start,
    const FourVectors &end, int collisionGroup, unsigned int mask, int mode,
    const CWorldCollideContextData *cache, const fltx4 &activeLanes, float traceTolerance)
{
    result.fraction = result.remaining = Four_Zeros;
    result.normal.x = result.normal.y = result.normal.z = Four_Zeros;
    if (!cache) return;
    result.fraction = ReplicateX4(2.0f);
    if (mode == 3)
    {
        fltx4 distance = ReplicateX4(FLT_MAX);
        FourVectors point, normal;
        // Native leaves these stack lanes unspecified until a candidate exists.
        // Defined zero values keep inactive/uncovered lanes free of stale data.
        point.x = point.y = point.z = normal.x = normal.y = normal.z = Four_Zeros;
        for (int plane = 0; plane < cache->m_nActivePlanes; ++plane)
        {
            if (!cache->m_bPlaneActive[plane]) continue;
            const fltx4 endDistance = DistanceToTrace(end, cache->m_TraceStartPnt[plane], cache->m_TraceEndPnt[plane], true);
            const fltx4 startDistance = DistanceToTrace(start, cache->m_TraceStartPnt[plane], cache->m_TraceEndPnt[plane], false);
            const fltx4 candidate = MaxSIMD(startDistance,endDistance);
            const fltx4 select = CmpLeSIMD(candidate,distance);
            // Both development and retail binaries use this bit expression,
            // not a floating-point minimum or a normal masked assignment.
            distance = OrSIMD(AndSIMD(candidate,distance),AndNotSIMD(distance,select));
            point.x = MaskedAssign(select,cache->m_PointOnPlane[plane].x,point.x);
            point.y = MaskedAssign(select,cache->m_PointOnPlane[plane].y,point.y);
            point.z = MaskedAssign(select,cache->m_PointOnPlane[plane].z,point.z);
            normal.x = MaskedAssign(select,cache->m_PlaneNormal[plane].x,normal.x);
            normal.y = MaskedAssign(select,cache->m_PlaneNormal[plane].y,normal.y);
            normal.z = MaskedAssign(select,cache->m_PlaneNormal[plane].z,normal.z);
        }
        const int traceLanes = TestSignSIMD(AndSIMD(CmpLtSIMD(ReplicateX4(traceTolerance),distance),activeLanes));
        for (int lane = 0; lane < 4; ++lane)
        {
            if (!(traceLanes & (1 << lane))) continue;
            const Vector from(SubFloat(start.x,lane),SubFloat(start.y,lane),SubFloat(start.z,lane));
            const Vector to(SubFloat(end.x,lane),SubFloat(end.y,lane),SubFloat(end.z,lane));
            const Vector delta = to-from;
            const float length = std::sqrt((delta.x*delta.x+delta.y*delta.y)+delta.z*delta.z);
            double scale = 300.0/(double(length)+0.01);
            if (5.0 > scale) scale = 5.0;
            const Vector extended = from+delta*float(scale);
            CBaseTrace trace;
            g_pParticleSystemMgr->Query()->TraceLine(from,extended,mask,nullptr,collisionGroup,&trace);
            if (trace.fraction < 1.0f)
            {
                const Vector hit = from+(extended-from)*trace.fraction;
                SubFloat(point.x,lane)=hit.x; SubFloat(point.y,lane)=hit.y; SubFloat(point.z,lane)=hit.z;
                SubFloat(normal.x,lane)=trace.plane.normal.x;
                SubFloat(normal.y,lane)=trace.plane.normal.y;
                SubFloat(normal.z,lane)=trace.plane.normal.z;
            }
            else
                SubFloat(normal.x,lane)=SubFloat(normal.y,lane)=SubFloat(normal.z,lane)=0.0f;
        }
        const fltx4 from = AddSIMD(AddSIMD(MulSIMD(SubSIMD(start.x,point.x),normal.x),
            MulSIMD(SubSIMD(start.y,point.y),normal.y)),MulSIMD(SubSIMD(start.z,point.z),normal.z));
        const fltx4 to = AddSIMD(AddSIMD(MulSIMD(SubSIMD(end.y,point.y),normal.y),
            MulSIMD(SubSIMD(end.x,point.x),normal.x)),MulSIMD(SubSIMD(end.z,point.z),normal.z));
        const fltx4 crossing = AndSIMD(AndSIMD(CmpLtSIMD(to,Four_Zeros),CmpLeSIMD(Four_Zeros,from)),activeLanes);
        if (TestSignSIMD(crossing))
        {
            const fltx4 fraction = DivSIMD(from,SubSIMD(from,to));
            const fltx4 select = AndSIMD(crossing,CmpLtSIMD(fraction,result.fraction));
            result.fraction = MaskedAssign(select,fraction,result.fraction);
            result.normal.x = MaskedAssign(select,normal.x,result.normal.x);
            result.normal.y = MaskedAssign(select,normal.y,result.normal.y);
            result.normal.z = MaskedAssign(select,normal.z,result.normal.z);
        }
    }
    result.remaining = MaxSIMD(Four_Zeros,SubSIMD(Four_Ones,result.fraction));
}

void ParticleWorldIntersect(ParticleWorldIntersection &result, const FourVectors &start,
    const FourVectors &end, int collisionGroup, unsigned int mask,
    const CWorldCollideContextData *cache, unsigned int activeLanes)
{
    result.fraction = result.remaining = Four_Zeros;
    result.normal.x = result.normal.y = result.normal.z = Four_Zeros;
    if (cache)
    {
        result.fraction = ReplicateX4(2.0f);
        for (int plane = 0; plane < cache->m_nActivePlanes; ++plane)
        {
            const FourVectors &point = cache->m_PointOnPlane[plane];
            const FourVectors &normal = cache->m_PlaneNormal[plane];
            const fltx4 from = AddSIMD(AddSIMD(
                MulSIMD(normal.y, SubSIMD(start.y, point.y)),
                MulSIMD(normal.x, SubSIMD(start.x, point.x))),
                MulSIMD(normal.z, SubSIMD(start.z, point.z)));
            const fltx4 to = AddSIMD(AddSIMD(
                MulSIMD(normal.y, SubSIMD(end.y, point.y)),
                MulSIMD(normal.x, SubSIMD(end.x, point.x))),
                MulSIMD(normal.z, SubSIMD(end.z, point.z)));
            const fltx4 crossing = AndSIMD(CmpLtSIMD(to, Four_Zeros), CmpLeSIMD(Four_Zeros, from));
            if (!TestSignSIMD(crossing)) continue;
            const fltx4 fraction = DivSIMD(from, SubSIMD(from, to));
            const fltx4 nearer = AndSIMD(crossing, CmpLtSIMD(fraction, result.fraction));
            result.fraction = MaskedAssign(nearer, fraction, result.fraction);
            result.normal.x = MaskedAssign(nearer, normal.x, result.normal.x);
            result.normal.y = MaskedAssign(nearer, normal.y, result.normal.y);
            result.normal.z = MaskedAssign(nearer, normal.z, result.normal.z);
        }
        result.remaining = MaxSIMD(Four_Zeros, SubSIMD(Four_Ones, result.fraction));
        return;
    }
    for (int lane = 0; lane < 4; ++lane)
    {
        if (!(activeLanes & (1u << lane))) continue;
        const Vector from(SubFloat(start.x, lane), SubFloat(start.y, lane), SubFloat(start.z, lane));
        const Vector to(SubFloat(end.x, lane), SubFloat(end.y, lane), SubFloat(end.z, lane));
        CBaseTrace trace;
        g_pParticleSystemMgr->Query()->TraceLine(from, to, mask, nullptr, collisionGroup, &trace);
        SubFloat(result.fraction, lane) = trace.fraction;
        SubFloat(result.remaining, lane) = trace.startsolid ? 0.0f : 1.0f - trace.fraction;
        SubFloat(result.normal.x, lane) = trace.plane.normal.x;
        SubFloat(result.normal.y, lane) = trace.plane.normal.y;
        SubFloat(result.normal.z, lane) = trace.plane.normal.z;
    }
}

void CWorldCollideContextData::SetBaseTrace(int index, const Vector &origin,
    const Vector &displacement, int collisionGroup, bool keepMiss)
{
    const Vector end = origin + displacement;
    CBaseTrace trace;
    g_pParticleSystemMgr->Query()->TraceLine(origin, end, 0x0200400b, nullptr,
        collisionGroup, &trace);
    if (trace.fraction < 1.0f)
    {
        m_bPlaneActive[index] = true;
        m_PointOnPlane[index].DuplicateVector(origin + displacement * trace.fraction);
        m_PlaneNormal[index].DuplicateVector(trace.plane.normal);
        m_TraceStartPnt[index].DuplicateVector(origin);
        m_TraceEndPnt[index].DuplicateVector(end);
    }
    else if (keepMiss)
    {
        // Native keeps the previous point but clears the normal on a miss.
        m_PlaneNormal[index].DuplicateVector(vec3_origin);
        m_TraceStartPnt[index].DuplicateVector(origin);
        m_TraceEndPnt[index].DuplicateVector(end);
        m_bPlaneActive[index] = true;
    }
    else
    {
        m_bPlaneActive[index] = false;
    }
}

void CWorldCollideContextData::CalculatePlanes(CParticleCollection *particles,
    int mode, int collisionGroup, const Vector *offset, float movementTolerance)
{
    if (m_nActivePlanes != 0 && mode == 2) return;
    Vector origin = particles->GetControlPointAtCurrentTime(0);
    if (offset) origin += *offset;
    if (m_flLastUpdateTime > 0.0f)
    {
        const Vector delta = origin - m_vecLastUpdateOrigin;
        const float distanceSquared = (delta.x * delta.x + delta.y * delta.y) + delta.z * delta.z;
        if (movementTolerance * movementTolerance > distanceSquared) return;
    }
    m_vecLastUpdateOrigin = origin;
    m_nActivePlanes = 0;
    if (mode == 2)
    {
        SetBaseTrace(0, origin, Vector(-1000.0f, 0.0f, 0.0f), collisionGroup, false);
        m_nActivePlanes = m_nNumFixedPlanes = 1;
        return;
    }
    if (mode != 1 && mode != 3) return;
    // Mode 1 deliberately performs both passes in the native implementation.
    for (int pass = mode == 1 ? 0 : 1; pass < 2; ++pass)
    {
        int index = 0;
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
                for (int z = -1; z <= 1; ++z)
                {
                    if (x == 0 && y == 0 && z == 0) continue;
                    SetBaseTrace(index++, origin,
                        Vector(float(x) * 1000.0f, float(y) * 1000.0f, float(z) * 1000.0f),
                        collisionGroup, pass != 0);
                }
        m_nActivePlanes = m_nNumFixedPlanes = index;
    }
}
