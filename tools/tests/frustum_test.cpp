#include "mathlib/ssemath.h"
#include "mathlib/vplane.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cmath>

static_assert(sizeof(fourplanes_t) == 160, "Plane packet ABI");
static_assert(sizeof(Frustum_t) == 320, "Frustum ABI");
static_assert(alignof(Frustum_t) == 16, "Frustum alignment");
static_assert(offsetof(fourplanes_t, dist) == 48, "Distance ABI");
static_assert(offsetof(fourplanes_t, xSign) == 64, "Sign-mask ABI");
static_assert(offsetof(fourplanes_t, nXAbs) == 112, "Absolute-normal ABI");

static uint32 state = 0x67234;
static float Random()
{
    state = state * 1664525u + 1013904223u;
    return float(int(state >> 16) - 32768) / 256.0f;
}

static bool CornerOracle(const VPlane *p, const Vector &lo, const Vector &hi)
{
    for (int i = 0; i < 6; ++i)
    {
        double furthest = -1e100;
        for (int corner = 0; corner < 8; ++corner)
        {
            double dot = 0;
            for (int axis = 0; axis < 3; ++axis)
                dot += double(p[i].m_Normal[axis]) * ((corner & (1 << axis)) ? hi[axis] : lo[axis]);
            if (dot > furthest) furthest = dot;
        }
        if (furthest < p[i].m_Dist) return true;
    }
    return false;
}

int main()
{
    Frustum_t f;
    unsigned char zero[sizeof(f)] = {};
    if (std::memcmp(&f, zero, sizeof(f))) return 1;
    VPlane p[6], roundtrip[6];
    // Exact plane contact must remain visible, from either normal direction.
    for (int axis = 0; axis < 3; ++axis)
        for (int sign = -1; sign <= 1; sign += 2)
        {
            f = Frustum_t();
            Vector n(0, 0, 0); n[axis] = float(sign);
            f.SetPlane(axis, n, 1);
            Vector point(0, 0, 0); point[axis] = float(sign);
            if (f.CullBox(point, point)) return 2;
            point[axis] *= 0.5f;
            if (!f.CullBox(point, point)) return 3;
        }
    uint32 digest = 2166136261u;
    for (int test = 0; test < 20000; ++test)
    {
        for (VPlane &plane : p)
        {
            plane.m_Normal.Init(Random(), Random(), Random());
            plane.m_Dist = Random();
        }
        f.SetPlanes(p);
        f.GetPlanes(roundtrip);
        if (std::memcmp(p, roundtrip, sizeof(p))) return 4;
        // Single-plane setters must yield identical cached packet contents.
        Frustum_t individual;
        for (int i = 0; i < 6; ++i) individual.SetPlane(i, p[i].m_Normal, p[i].m_Dist);
        if (std::memcmp(&f, &individual, sizeof(f))) return 5;
        Vector center(Random(), Random(), Random());
        Vector extents(fabsf(Random()), fabsf(Random()), fabsf(Random()));
        Vector low = center - extents, high = center + extents;
        const bool expected = CornerOracle(p, low, high);
        const fltx4 slo = LoadUnaligned3SIMD(low.Base()), shi = LoadUnaligned3SIMD(high.Base());
        const fltx4 sc = LoadUnaligned3SIMD(center.Base()), se = LoadUnaligned3SIMD(extents.Base());
        if (f.CullBox(low, high) != expected || f.CullBox(slo, shi) != expected ||
            f.CullBoxCenterExtents(center, extents) != expected ||
            f.CullBoxCenterExtents(sc, se) != expected) return 6;
        // Allows the same executable source to be compared with the old archive.
        for (unsigned char byte : reinterpret_cast<const unsigned char (&)[sizeof(f)]>(f))
            digest = (digest ^ byte) * 16777619u;
        digest = (digest ^ unsigned(expected)) * 16777619u;
    }
    std::printf("Frustum layout, round trips, boundaries and 20000 corner-oracle cases passed; digest %08x\n", digest);
    return 0;
}
