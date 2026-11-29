#include "mathlib/mathlib.h"
#include "mathlib/ssemath.h"
#include "mathlib/vmatrix.h"
#include <cstdio>
#include <cmath>

static unsigned state = 12347;
static float Random()
{
    state = state * 1664525u + 1013904223u;
    return (float(state >> 16) - 32768) / 4096;
}
static bool Near(float a, double b) { return std::fabs(a-b) < 2e-5 * (1 + std::fabs(b)); }

int main(int argc, char **argv)
{
    FILE *out = argc > 1 ? std::fopen(argv[1], "wb") : nullptr;
    if (argc > 1 && !out) return 1;
    if (Q_log2(0) != 0 || Q_log2(1) != 0 || Q_log2(~0u) != 31) return 2;
    for (unsigned bit = 1; bit < 32; ++bit)
        if (Q_log2(1u << bit) != bit || Q_log2((1u << bit)-1) != bit-1) return 3;
    Vector low(-1,-2,-3), high(1,2,3);
    if (!AreBoundsValid(low,high) || AreBoundsValid(high,low) ||
        !IsPointInBounds(low,low,high) || !IsPointInBounds(high,low,high) ||
        IsPointInBounds(Vector(0,0,4),low,high)) return 4;
    matrix3x4_t identity; SetIdentityMatrix(identity);
    FourVectors::RotateManyBy(nullptr, 0, identity, nullptr);
    for (int iteration = 0; iteration < 10000; ++iteration)
    {
        Vector from(Random(),Random(),Random()), to(Random(),Random(),Random());
        VectorNormalize(from); VectorNormalize(to);
        VMatrix rotation = SetupMatrixAxisToAxisRot(from,to);
        Vector mapped; Vector3DMultiply(rotation,from,mapped);
        for (int axis=0;axis<3;++axis) if (!Near(mapped[axis],to[axis])) return 5;
        if (out && std::fwrite(&rotation,sizeof(rotation),1,out)!=1) return 6;
        matrix3x4a_t a,b,product;
        for(int row=0;row<3;++row) for(int col=0;col<4;++col) {a[row][col]=Random();b[row][col]=Random();}
        ConcatTransforms_Aligned(a,b,product);
        for(int row=0;row<3;++row) for(int col=0;col<4;++col)
        {
            double expected = col==3 ? a[row][3] : 0;
            for(int k=0;k<3;++k) expected += double(a[row][k])*b[k][col];
            if (!Near(product[row][col],expected)) return 7;
        }
        if(out && std::fwrite(&product,sizeof(product),1,out)!=1) return 8;
        FourVectors input,rotated,start,end,closest;
        for(int lane=0;lane<4;++lane) { SubFloat(input.x,lane)=Random(); SubFloat(input.y,lane)=Random(); SubFloat(input.z,lane)=Random(); }
        FourVectors::RotateManyBy(&input,1,a,&rotated);
        for(int row=0;row<3;++row)
        {
            const fltx4 &component=row==0?rotated.x:row==1?rotated.y:rotated.z;
            for(int lane=0;lane<4;++lane)
            {
                double expected=double(a[row][0])*SubFloat(input.x,lane)+double(a[row][1])*SubFloat(input.y,lane)+double(a[row][2])*SubFloat(input.z,lane);
                if(!Near(SubFloat(component,lane),expected)) return 9;
            }
        }
        start.x=ReplicateX4(1); start.y=start.z=Four_Zeros;
        end.x=ReplicateX4(3);end.y=end.z=Four_Zeros;
        fltx4 t;
        FourVectors::CalcClosestPointOnLineSIMD(input,start,end,closest,&t);
        for(int lane=0;lane<4;++lane)
            if(!Near(SubFloat(closest.x,lane),SubFloat(input.x,lane)) || SubFloat(closest.y,lane)!=0 || SubFloat(closest.z,lane)!=0 ||
               !Near(SubFloat(t,lane),(SubFloat(input.x,lane)-1)/2)) return 10;
        if(out && (std::fwrite(&rotated,sizeof(rotated),1,out)!=1 || std::fwrite(&closest,sizeof(closest),1,out)!=1 || std::fwrite(&t,sizeof(t),1,out)!=1)) return 11;
    }
    const Vector x(1,0,0), minusX(-1,0,0);
    VMatrix opposite=SetupMatrixAxisToAxisRot(x,minusX);
    for(int row=0;row<4;++row) for(int col=0;col<4;++col)
        if(opposite[row][col] != (row==col?1:0)) return 12;
    if(out && std::fclose(out)) return 13;
    std::puts("Geometry: 10000 rotation/composition/line cases, bounds, log2 and degenerate-axis checks passed.");
    return 0;
}
