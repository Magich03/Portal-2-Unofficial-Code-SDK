#include "mathlib/eigen.h"
#include <cmath>

Quaternion Diagonalizer(const matrix3x4_t &matrix, Vector &diagonal)
{
    Quaternion q(0,0,0,1);
    // Jacobi rotations, accumulating the basis as a quaternion. Preserve the
    // Portal 2 iteration limit, pivot tie order and float stopping conditions.
    for (int iteration=0; iteration<24; ++iteration)
    {
        matrix3x4_t rotation, transpose, intermediate={}, d={};
        QuaternionMatrix(q, rotation);
        for (int row=0; row<3; ++row)
        {
            for (int col=0; col<3; ++col) transpose[row][col]=rotation[col][row];
            transpose[row][3]=0;
            VectorIRotate(transpose[row],matrix,intermediate[row]);
        }
        for (int row=0; row<3; ++row) VectorIRotate(intermediate[row],rotation,d[row]);
        diagonal.Init(d[0][0],d[1][1],d[2][2]);
        float off[3]={d[1][2],d[0][2],d[0][1]};
        float magnitude[3]={std::fabs(off[0]),std::fabs(off[1]),std::fabs(off[2])};
        int axis=(magnitude[0]>magnitude[1] && magnitude[0]>magnitude[2]) ? 0 :
            (magnitude[1]>magnitude[2] ? 1 : 2);
        if (off[axis]==0) break;
        int next=(axis+1)%3, last=(axis+2)%3;
        float theta=(d[last][last]-d[next][next])/(2.0f*off[axis]);
        float sign=theta>0 ? 1.0f : -1.0f;
        theta*=sign;
        float tangent=sign/(theta+(theta<1000000.0f ? std::sqrt(theta*theta+1.0f) : theta));
        float cosine=1.0f/std::sqrt(tangent*tangent+1.0f);
        if (cosine==1.0f) break;
        Quaternion step(0,0,0,0);
        step[axis]=-std::sqrt((1.0f-cosine)*0.5f)*sign;
        step.w=std::sqrt(1.0f-step[axis]*step[axis]);
        if (step.w==1.0f) break;
        QuaternionMult(q,step,q);
        QuaternionNormalize(q);
    }
    return q;
}
