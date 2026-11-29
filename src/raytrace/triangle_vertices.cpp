#include "raytrace.h"

void CacheOptimizedTriangle::ExtractVerticesFromIntersectionFormat(Vector &v0, Vector &v1, Vector &v2) const
{
    const TriIntersectData_t &triangle = m_Data.m_IntersectData;
    const float *edge = triangle.m_ProjectedEdgeEquations;
    const int x = triangle.m_nCoordSelect0, y = triangle.m_nCoordSelect1;
    const int dropped = (y + 1) % 3;
    const float inverse = 1.0f / (edge[0] * edge[4] - edge[3] * edge[1]);

    // The two stored edge functions are barycentric coordinates for v2 and v0.
    v0[x] = ((edge[5] - 1.0f) * edge[1] - edge[4] * edge[2]) * inverse;
    v0[y] = (edge[3] * edge[2] - (edge[5] - 1.0f) * edge[0]) * inverse;
    v1[x] = (edge[5] * edge[1] - edge[2] * edge[4]) * inverse;
    v1[y] = (edge[3] * edge[2] - edge[5] * edge[0]) * inverse;
    v2[x] = (edge[5] * edge[1] - (edge[2] - 1.0f) * edge[4]) * inverse;
    v2[y] = ((edge[2] - 1.0f) * edge[3] - edge[5] * edge[0]) * inverse;
    v0[dropped] = v1[dropped] = v2[dropped] = 0.0f;

    const Vector normal(triangle.m_flNx, triangle.m_flNy, triangle.m_flNz);
    const float inverseNormal = 1.0f / normal[dropped];
    Vector *vertices[] = { &v0, &v1, &v2 };
    for (Vector *vertex : vertices)
    {
        const float distance = ((vertex->x * normal.x + vertex->y * normal.y)
            + vertex->z * normal.z) - triangle.m_flD;
        (*vertex)[dropped] -= distance * inverseNormal;
    }
}
