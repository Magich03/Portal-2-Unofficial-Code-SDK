// Quaternion logarithmic averaging used by Portal 2 bone constraints.
#include "mathlib/mathlib.h"
#include <cmath>

const Quaternion quat_identity(0, 0, 0, 1);

void QuaternionLn(const Quaternion &p, Quaternion &q)
{
    const float x2 = p.x*p.x, y2 = p.y*p.y, z2 = p.z*p.z;
    const float length = sqrtf(x2 + y2 + z2);
    const float scale = length > 1e-5f ? float(std::atan2(double(length), double(p.w))) / length : 0;
    const float real = 0.5f * float(std::log(double(p.w*p.w + x2 + y2 + z2)));
    q.Init(p.x*scale, p.y*scale, p.z*scale, real);
}

void QuaternionExp(const Quaternion &p, Quaternion &q)
{
    const float length = sqrtf(p.y*p.y + p.z*p.z + p.x*p.x);
    const float magnitude = float(std::exp(double(p.w)));
    const float scale = length >= 1e-5f ? float(std::sin(double(length))) / length * magnitude : 0;
    const float real = float(std::cos(double(length))) * magnitude;
    q.Init(p.x*scale, p.y*scale, p.z*scale, real);
}

void QuaternionAverageExponential(Quaternion &q, int count, const Quaternion *values, const float *weights)
{
    if (count == 1) { q = values[0]; return; }
    float total = 0;
    for (int i=0; i<count; ++i) total += weights ? weights[i] : 1.0f;
    const float inverse = total > 0 ? 1.0f / total : 1.0f;
    Quaternion sum(0,0,0,0);
    for (int i=0; i<count; ++i)
    {
        Quaternion aligned, logarithm;
        QuaternionAlign(values[0], values[i], aligned);
        QuaternionLn(aligned, logarithm);
        const float weight = weights ? weights[i]*inverse : inverse;
        for (int j=0; j<4; ++j) sum[j] += logarithm[j]*weight;
    }
    QuaternionExp(sum, q);
}
