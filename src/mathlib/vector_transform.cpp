#include "mathlib/mathlib.h"

// Retain the SDK entry-point names without requiring architecture-specific assembly.
// Inputs/outputs are three floats (no SIMD alignment or fourth float required).
// As with VectorTransform/VectorRotate, input and output must not overlap.
void VectorTransformSSE(const float *input,const matrix3x4_t &matrix,float *output)
{
    for(int row=0;row<3;++row)
        output[row]=((input[0]*matrix[row][0]+input[1]*matrix[row][1])+
                     input[2]*matrix[row][2])+matrix[row][3];
}

void VectorRotateSSE(const float *input,const matrix3x4_t &matrix,float *output)
{
    for(int row=0;row<3;++row)
        output[row]=(input[0]*matrix[row][0]+input[1]*matrix[row][1])+
                     input[2]*matrix[row][2];
}
