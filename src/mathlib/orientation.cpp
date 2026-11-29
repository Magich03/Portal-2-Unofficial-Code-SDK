#include "mathlib/mathlib.h"
#include <cmath>
#include <cfloat>

// Preserve the single-precision evaluation order of the Portal 2 library.
static void NormalizeOrientationVector(Vector &v)
{
    float scale = 1.0f / (std::sqrt((v.z*v.z + v.y*v.y) + v.x*v.x) + FLT_EPSILON);
    v.x *= scale; v.y *= scale; v.z *= scale;
}

void VectorPerpendicularToVector(const Vector &in, Vector *out)
{
    out->y = 0.0f;
    out->x = (in.y*in.y)*(1.0f-in.z) + in.z;
    out->z = -0.0f-in.x;
    float scale = 1.0f / (std::sqrt(out->x*out->x + out->z*out->z) + FLT_EPSILON);
    out->x *= scale; out->y *= scale; out->z *= scale;
    float projection = (out->y*in.y + out->z*in.z) + out->x*in.x;
    out->x -= in.x*projection;
    out->y -= in.y*projection;
    out->z -= in.z*projection;
    NormalizeOrientationVector(*out);
}

void QuaternionLookAt(const Vector &forward, const Vector &referenceUp, Quaternion &q)
{
    Vector f = forward;
    float scale = 1.0f / (std::sqrt((f.y*f.y + f.x*f.x) + f.z*f.z) + FLT_EPSILON);
    f.x *= scale; f.y *= scale; f.z *= scale;
    float projection = (referenceUp.y*f.y + referenceUp.x*f.x) + referenceUp.z*f.z;
    Vector u(referenceUp.x-f.x*projection, referenceUp.y-f.y*projection, referenceUp.z-f.z*projection);
    NormalizeOrientationVector(u);
    Vector r(f.y*u.z-f.z*u.y, f.z*u.x-f.x*u.z, f.x*u.y-f.y*u.x);
    NormalizeOrientationVector(r);
    // This API uses +Y as forward, with basis columns [right, forward, up].
    // Retain its trace-based behavior at degenerate and half-turn inputs.
    q.x = f.z-u.y;
    q.y = u.x-r.z;
    q.z = r.y-f.x;
    q.w = ((u.z+f.y)+r.x)+1.0f;
    float lengthSquared = ((q.x*q.x+q.y*q.y)+q.z*q.z)+q.w*q.w;
    if (lengthSquared != 0.0f)
    {
        scale = 1.0f/std::sqrt(lengthSquared);
        q.x *= scale; q.y *= scale; q.z *= scale; q.w *= scale;
    }
}
