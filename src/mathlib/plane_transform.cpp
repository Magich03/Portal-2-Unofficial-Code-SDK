#include "mathlib/vmatrix.h"

void MatrixTransformPlane(const VMatrix &matrix,const cplane_t &input,cplane_t &output)
{
    // Preserve the input before writing so an in-place transform is defined.
    const Vector normal=input.normal;
    const float distance=input.dist;
    output.normal.x=(matrix[0][1]*normal.y+matrix[0][2]*normal.z)+matrix[0][0]*normal.x;
    output.normal.y=(matrix[1][0]*normal.x+matrix[1][1]*normal.y)+matrix[1][2]*normal.z;
    output.normal.z=(matrix[2][0]*normal.x+matrix[2][1]*normal.y)+matrix[2][2]*normal.z;
    const Vector &n=output.normal;
    float scaledDistance=((n.x*n.x+n.y*n.y)+n.z*n.z)*distance;
    output.dist=((n.y*matrix[1][3]+n.z*matrix[2][3])+n.x*matrix[0][3])+scaledDistance;
    // This is the SDK's orthogonal-transform convention, not a general
    // inverse-transpose plane transform. Type/sign bits are caller-owned.
}
