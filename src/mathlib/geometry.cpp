// Portal 2 geometry entry points, using the public math types directly.
#include "mathlib/mathlib.h"
#include "mathlib/ssemath.h"
#include "mathlib/vmatrix.h"

bool AreBoundsValid(const Vector &low, const Vector &high)
{
    for (int i = 0; i < 3; ++i) if (low[i] > high[i]) return false;
    return true;
}

bool IsPointInBounds(const Vector &point, const Vector &low, const Vector &high)
{
    for (int i = 0; i < 3; ++i)
        if (low[i] > point[i] || point[i] > high[i]) return false;
    return true;
}

size_t Q_log2(unsigned int value)
{
    size_t result = 0;
    while (value >>= 1) ++result;
    return result;
}

void FourVectors::RotateManyBy(FourVectors * RESTRICT input, unsigned int count,
                              const matrix3x4_t &matrix, FourVectors * RESTRICT output)
{
    for (unsigned int i = 0; i < count; ++i)
    {
        output[i] = input[i];
        output[i].RotateBy(matrix);
    }
}

fltx4 FourVectors::CalcClosestPointToLineTSIMD(const FourVectors &point,
    const FourVectors &a, const FourVectors &b, FourVectors &direction)
{
    direction = b;
    direction -= a;
    // Keep the reference's dot(P,D)-dot(A,D) ordering. This is an infinite
    // line projection, not a clamped segment; a zero-length line is undefined.
    return DivSIMD(SubSIMD(point * direction, a * direction), direction * direction);
}

void FourVectors::CalcClosestPointOnLineSIMD(const FourVectors &point,
    const FourVectors &a, const FourVectors &b, FourVectors &closest, fltx4 *outT)
{
    FourVectors direction;
    const fltx4 t = CalcClosestPointToLineTSIMD(point, a, b, direction);
    if (outT) *outT = t;
    direction *= t;
    direction += a;
    closest = direction;
}

VMatrix SetupMatrixAxisToAxisRot(const Vector &from, const Vector &to)
{
    Vector axis;
    CrossProduct(from, to, axis);
    const float sine = sqrtf(axis.z * axis.z + axis.y * axis.y + axis.x * axis.x);
    const float cosine = from.x * to.x + from.z * to.z + from.y * to.y;
    VMatrix result;
    result.Identity();
    // The reference returns identity for collinear axes, including antiparallel
    // axes. Preserve that API behavior rather than choosing an arbitrary axis.
    if (!(sine > 0.0f)) return result;
    axis *= 1.0f / sine;
    const float k = 1.0f - cosine;
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            result[row][col] = axis[row] * axis[col] * k + (row == col ? cosine : 0.0f);
    result[0][1] -= axis.z * sine;
    result[1][0] += axis.z * sine;
    result[0][2] += axis.y * sine;
    result[2][0] -= axis.y * sine;
    result[1][2] -= axis.x * sine;
    result[2][1] += axis.x * sine;
    return result;
}
