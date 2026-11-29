#include "mathlib/convex_bounds.h"
#include <vector>
#include <algorithm>

bool FindConvexShapeLooseAABB(const fltx4 *planes, int count, Vector *mins, Vector *maxs)
{
    if ((!mins && !maxs) || !planes || count <= 0) return false;
    struct Plane { Vector normal; float distance; };
    std::vector<Plane> expanded(count);
    for (int i = 0; i < count; ++i)
    {
        expanded[i].normal.Init(SubFloat(planes[i], 0), SubFloat(planes[i], 1), SubFloat(planes[i], 2));
        expanded[i].distance = SubFloat(planes[i], 3) - 100.0f;
    }
    // A clipped convex quad gains at most one vertex per clipping plane.
    // Reuse two buffers instead of retaining every polygon on the stack.
    std::vector<Vector> first(size_t(count) + 4), second(size_t(count) + 4);
    Vector low, high;
    bool found = false;
    for (int i = 0; i < count; ++i)
    {
        Vector *input = first.data(), *output = second.data();
        int vertices = PolyFromPlane(input, expanded[i].normal, expanded[i].distance, 100000.0f);
        for (int j = 0; j < count; ++j)
        {
            if (j == i) continue;
            vertices = ClipPolyToPlane(input, vertices, output, expanded[j].normal, expanded[j].distance, 0.0f);
            std::swap(input, output);
            if (vertices < 3) break;
        }
        if (vertices < 3) continue;
        if (!found) { low = high = input[0]; found = true; }
        for (int v = 0; v < vertices; ++v)
            for (int axis = 0; axis < 3; ++axis)
            {
                if (input[v][axis] < low[axis]) low[axis] = input[v][axis];
                if (input[v][axis] > high[axis]) high[axis] = input[v][axis];
            }
    }
    if (!found) return false;
    if (mins) *mins = low;
    if (maxs) *maxs = high;
    return true;
}
