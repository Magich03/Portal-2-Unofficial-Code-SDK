#include "mathlib/cholesky.h"
#include <cmath>

namespace
{
float NonnegativeRoot(float value)
{
    return std::sqrt(value >= 0.0f ? value : 0.0f);
}

float ReciprocalDiagonal(float value)
{
    return 1.0f / (value > 1.0e-8f ? value : 1.0e-8f);
}
}

bool Cholesky3x3_t::Init(float a00, float a10, float a11,
                       float a20, float a21, float a22)
{
    m_00 = NonnegativeRoot(a00);
    m_inv00 = ReciprocalDiagonal(m_00);
    m_10 = a10 * m_inv00;
    m_11 = NonnegativeRoot(a11 - m_10 * m_10);
    m_inv11 = ReciprocalDiagonal(m_11);
    m_20 = a20 * m_inv00;
    m_21 = (a21 - m_20 * m_10) * m_inv11;
    m_22 = NonnegativeRoot((a22 - m_20 * m_20) - m_21 * m_21);
    m_inv22 = ReciprocalDiagonal(m_22);
    return IsValid();
}

bool Cholesky3x3_t::IsValid()
{
    // Preserve the SDK's conditioning cutoff, including initialized state on failure.
    return (m_inv22 + m_inv11) + m_inv00 < 1.0e7f;
}

void Cholesky3x3_t::FillLeft(matrix3x4_t &l)
{
    l = matrix3x4_t(m_00, 0, 0, 0, m_10, m_11, 0, 0, m_20, m_21, m_22, 0);
}

void Cholesky3x3_t::FillRight(matrix3x4_t &r)
{
    r = matrix3x4_t(m_00, m_10, m_20, 0, 0, m_11, m_21, 0, 0, 0, m_22, 0);
}

const Vector Cholesky3x3_t::SolveLeft(const Vector &b)
{
    Vector result;
    result.x = b.x * m_inv00;
    result.y = (b.y - m_10 * result.x) * m_inv11;
    result.z = ((b.z - m_20 * result.x) - m_21 * result.y) * m_inv22;
    return result;
}

const Vector Cholesky3x3_t::SolveRight(const Vector &b)
{
    Vector result;
    result.z = b.z * m_inv22;
    result.y = (b.y - m_21 * result.z) * m_inv11;
    result.x = ((b.x - m_20 * result.z) - m_10 * result.y) * m_inv00;
    return result;
}
