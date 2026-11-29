// Polynomial coefficients and range reduction from Valve's mathlib/sse.cpp.
// Copyright Valve Corporation, All rights reserved.
// See src/third_party/valve-source-sdk-2013/LICENSE.
// Scalar implementation with explicit float rounding, no inline assembly or
// CPU dispatch. Compile without reassociation or fused multiply-add contraction.
#include <cstdint>
#include <cstring>
#include <limits>

namespace
{
float FromBits(std::uint32_t bits)
{
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

std::uint32_t Bits(float value)
{
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

float Magnitude(float value) { return FromBits(Bits(value) & 0x7fffffffu); }

// Match the reference's CVTTSS2SI result without undefined C++ conversions
// for NaN, infinity or inputs outside the signed-integer range.
std::uint32_t Quadrant(float scaled)
{
    if (!(scaled >= 0.0f && scaled < 2147483648.0f)) return 0x80000000u;
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(scaled));
}

float Fraction(float scaled, std::uint32_t quadrant)
{
    const float integer = quadrant == 0x80000000u ? -2147483648.0f : float(quadrant);
    const float fraction = scaled - integer;
    // SSE MINSS selects its second operand for an unordered comparison.
    return fraction < 1.0f ? fraction : 1.0f;
}

float Polynomial(float position, std::uint32_t sign)
{
    const float square = position * position;
    float value = square * -0.468175413106023168e-2f;
    value = value + 0.7969262624561800806e-1f;
    value = value * square;
    value = value + -0.64596409750621907082e0f;
    value = value * square;
    value = value + 0.15707963267948963959e1f;
    return value * FromBits(Bits(position) | sign);
}

constexpr float TwoOverPi = 0.63661977236758134308f;
constexpr float HalfPi = 1.57079632679489661923f;
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
              "Portal 2 fast trigonometry requires IEEE-754 binary32");
}

void FastSinCos(float x, float *s, float *c)
{
    const float scaled = Magnitude(x * TwoOverPi);
    const std::uint32_t quadrant = Quadrant(scaled);
    const float fraction = Fraction(scaled, quadrant);
    const float complement = 1.0f - fraction;
    const float sinPosition = (quadrant & 1u) ? complement : fraction;
    const float cosPosition = (quadrant & 1u) ? fraction : complement;
    *s = Polynomial(sinPosition, ((quadrant << 30) ^ Bits(x)) & 0x80000000u);
    *c = Polynomial(cosPosition, ((quadrant + 1u) << 30) & 0x80000000u);
}

float FastCos(float x)
{
    // Keep the standalone cosine's distinct range reduction: callers relied
    // on these rounding characteristics, which differ from FastSinCos's cosine.
    const float shifted = Magnitude(x) + HalfPi;
    const float scaled = shifted * TwoOverPi;
    const std::uint32_t quadrant = Quadrant(scaled);
    const float fraction = Fraction(scaled, quadrant);
    return Polynomial((quadrant & 1u) ? 1.0f - fraction : fraction,
                      (quadrant << 30) & 0x80000000u);
}
