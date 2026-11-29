#include "polygon_internal.h"
#include <cmath>

// Convex half-space test used by the decomposition algorithm. The tolerance
// is measured against the unnormalized edge plane, as in the Portal 2 library.
bool IsPointInPolygon(const CUtlVector<Vector> &points, const SubPolygon_t &polygon,
    const Vector &normal, const Vector &point)
{
    Vector previous = SubPolygon_t::GetPoint(points, polygon.GetVertexIndex(-1));
    for(int i=0; i<polygon.m_Indices.Count(); ++i)
    {
        const Vector &current = SubPolygon_t::GetPoint(points, polygon.GetVertexIndex(i));
        Vector edge = current - previous;
        Vector side(edge.y*normal.z - edge.z*normal.y,
                    edge.z*normal.x - edge.x*normal.z,
                    edge.x*normal.y - edge.y*normal.x);
        Vector offset = point - previous;
        float distance = (offset.z*side.z + offset.y*side.y) + offset.x*side.x;
        if(distance < -POINT_IN_POLYGON_EPSILON) return false;
        previous = current;
    }
    return true;
}

// Scan the half-open cyclic range of the remaining polygon, excluding points
// coincident with a partition vertex. Bridged holes deliberately duplicate
// vertices; those duplicates must not prevent a convex partition being cut.
bool PointsInsideConvexArea(const CUtlVector<Vector> &points, const SubPolygon_t &remaining,
    const Vector &normal, int first, int end, const SubPolygon_t &partition)
{
    const int count = remaining.m_Indices.Count();
    first %= count;
    end %= count;
    if(first < 0) first += count;
    if(end < 0) end += count;
    for(int i=first; i!=end; i=(i+1)%count)
    {
        const Vector &point = SubPolygon_t::GetPoint(points, remaining.GetVertexIndex(i));
        if(!IsPointInPolygon(points, partition, normal, point)) continue;
        bool duplicate = false;
        for(int j=0; j<partition.m_Indices.Count(); ++j)
        {
            const Vector &vertex = SubPolygon_t::GetPoint(points, partition.GetVertexIndex(j));
            if(std::fabs(vertex.x-point.x) <= POINT_IN_POLYGON_EPSILON &&
               std::fabs(vertex.y-point.y) <= POINT_IN_POLYGON_EPSILON &&
               std::fabs(vertex.z-point.z) <= POINT_IN_POLYGON_EPSILON)
            {
                duplicate = true;
                break;
            }
        }
        if(!duplicate) return true;
    }
    return false;
}

