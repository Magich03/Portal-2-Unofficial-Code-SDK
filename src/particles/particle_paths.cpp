#include "particles/particles.h"
#include <cmath>

void CParticleCollection::CalculatePathValues(const CPathParameters &path, float time,
    Vector *start, Vector *middle, Vector *end)
{
    Vector first, last;
    GetControlPointAtTime(path.m_nStartControlPointNumber, time, &first);
    GetControlPointAtTime(path.m_nEndControlPointNumber, time, &last);
    const Vector delta = last - first;
    Vector midpoint = delta * path.m_flMidPoint + first;
    if (path.m_nBulgeControl == 0)
    {
        // The native path uses fixed sample IDs and does not advance the
        // collection's random-query counter.
        Vector offset;
        RandomVector(0, -path.m_flBulge, path.m_flBulge, &offset);
        midpoint += offset;
    }
    else
    {
        const int point = path.m_nBulgeControl == 2
            ? path.m_nEndControlPointNumber : path.m_nStartControlPointNumber;
        const Vector forward = ControlPoint(point).m_ForwardVector;
        const float distance = std::sqrt((delta.y * delta.y + delta.z * delta.z) + delta.x * delta.x);
        float perpendicularity = 0.0f;
        if (double(distance) > 0.000001)
        {
            const float inverse = float(1.0 / double(distance));
            const Vector direction = delta * inverse;
            const float alignment = (forward.y * direction.y + forward.x * direction.x) + forward.z * direction.z;
            perpendicularity = 1.0f - std::fabs(alignment);
        }
        const float forwardLength = std::sqrt((forward.y * forward.y + forward.z * forward.z) + forward.x * forward.x);
        if (double(forwardLength) > 0.000001)
        {
            const float scale = ((path.m_flBulge * distance) * perpendicularity) / forwardLength;
            midpoint += forward * scale;
        }
    }
    *start = first;
    *middle = midpoint;
    *end = last;
}
