#include "mathlib/ssemath.h"

FourVectors CurlNoiseSIMD(const FourVectors &position)
{
    const FourVectors a = DNoiseSIMD(position);
    FourVectors shifted;
    shifted.x = AddSIMD(position.x, ReplicateX4(43.256f));
    shifted.y = AddSIMD(position.y, ReplicateX4(-67.89f));
    shifted.z = AddSIMD(position.z, ReplicateX4(1338.2f));
    const FourVectors b = DNoiseSIMD(shifted);
    // The second offset is relative to the first sample, not the input.
    // Keep the additions separate: combining offsets changes lattice rounding.
    shifted.x = AddSIMD(shifted.x, ReplicateX4(-129.856f));
    shifted.y = AddSIMD(shifted.y, ReplicateX4(-967.23f));
    shifted.z = AddSIMD(shifted.z, ReplicateX4(2338.98f));
    const FourVectors c = DNoiseSIMD(shifted);
    FourVectors result;
    result.x = SubSIMD(c.y, b.z);
    result.y = SubSIMD(a.z, c.x);
    result.z = SubSIMD(b.x, a.y);
    return result;
}
