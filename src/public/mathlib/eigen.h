#ifndef MATHLIB_EIGEN_H
#define MATHLIB_EIGEN_H

#include "mathlib/mathlib.h"

// Diagonalize the symmetric 3x3 part of matrix. The returned quaternion's
// rotation columns are the eigenvectors; diagonal contains their unsorted
// eigenvalues. The affine translation column is ignored.
Quaternion Diagonalizer(const matrix3x4_t &matrix, Vector &diagonal);

#endif
