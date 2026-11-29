#include "mathlib/cholesky.h"
#include <cstdio>
#include <cmath>

static unsigned randomState = 17382;
static float Random()
{
    randomState = randomState * 1664525u + 1013904223u;
    return float(randomState >> 8) / 8388608.0f - 1.0f;
}

static bool Residual(const matrix3x4_t &m, const Vector &x, const Vector &b)
{
    for (int row = 0; row < 3; ++row)
    {
        double value = 0, scale = 1 + std::fabs(double(b[row]));
        for (int col = 0; col < 3; ++col)
        {
            double term = double(m[row][col]) * x[col];
            value += term;
            scale += std::fabs(term);
        }
        if (!std::isfinite(value) || std::fabs(value - b[row]) > 2e-6 * scale)
            return false;
    }
    return true;
}

int main(int argc, char **argv)
{
    FILE *output = argc > 1 ? std::fopen(argv[1], "wb") : nullptr;
    if (argc > 1 && !output) return 1;
    for (int test = 0; test < 10000; ++test)
    {
        matrix3x4_t seed, m;
        seed = matrix3x4_t(2 + Random(), 0, 0, 0, Random(), 2 + Random(), 0, 0,
                  Random(), Random(), 2 + Random(), 0);
        // Build positive definite input independently as L L-transpose.
        for (int row = 0; row < 3; ++row)
        {
            m[row][3] = 0;
            for (int col = 0; col < 3; ++col)
            {
                double sum = 0;
                for (int k = 0; k < 3; ++k) sum += double(seed[row][k]) * seed[col][k];
                m[row][col] = float(sum);
            }
        }
        Cholesky3x3_t factor(m);
        if (!factor.IsValid()) return 2;
        matrix3x4_t left, right;
        factor.FillLeft(left); factor.FillRight(right);
        for (int row = 0; row < 3; ++row)
        {
            if (left[row][3] != 0 || right[row][3] != 0) return 3;
            for (int col = 0; col < 3; ++col)
            {
                if (left[row][col] != right[col][row]) return 4;
                double sum = 0;
                for (int k = 0; k < 3; ++k) sum += double(left[row][k]) * right[k][col];
                if (std::fabs(sum - m[row][col]) > 2e-6 * (1 + std::fabs(m[row][col]))) return 5;
            }
        }
        Vector b(Random()*10, Random()*10, Random()*10);
        Vector x = factor.Solve(b), xl = factor.SolveLeft(b), xr = factor.SolveRight(b);
        if (!Residual(m,x,b) || !Residual(left,xl,b) || !Residual(right,xr,b)) return 6;
        for (int row = 0; row < 3; ++row) m[row][3] = -b[row];
        if (!Residual(m,CholeskySolve(m),b)) return 7;
        if (output)
        {
            if (std::fwrite(&factor,sizeof(factor),1,output)!=1 ||
                std::fwrite(&left,sizeof(left),1,output)!=1 ||
                std::fwrite(&right,sizeof(right),1,output)!=1 ||
                std::fwrite(&x,sizeof(x),1,output)!=1 ||
                std::fwrite(&xl,sizeof(xl),1,output)!=1 ||
                std::fwrite(&xr,sizeof(xr),1,output)!=1) return 8;
        }
    }
    const float edges[][6] = {
        {0,0,0,0,0,0}, {-1,0,1,0,0,1}, {1,2,1,0,0,1},
        {1,0,1,0,0,0}, {1e-16f,0,1e-16f,0,0,1e-16f},
        {1e-12f,0,1e-12f,0,0,1e-12f}, {1,0,1,0,0,1}
    };
    for (int i=0;i<7;++i)
    {
        const float *e=edges[i];
        Cholesky3x3_t factor(1,0,1,0,0,1);
        bool valid=factor.Init(e[0],e[1],e[2],e[3],e[4],e[5]);
        if (valid!=factor.IsValid() || valid!=(i>=5)) return 9;
        if (output && std::fwrite(&factor,sizeof(factor),1,output)!=1) return 8;
    }
    if (output && std::fclose(output)) return 10;
    std::puts("Cholesky: 10000 positive definite systems, factor reconstruction, triangular/full solve residuals, and seven degeneracy cases passed.");
    return 0;
}
