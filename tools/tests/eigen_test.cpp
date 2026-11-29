#include "mathlib/eigen.h"
#include <cstdio>
#include <cmath>
static unsigned state=8937;
static float Random(){state=state*1664525u+1013904223u;return (float(state>>8)-8388608.0f)/8192.0f;}
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(!out)return 1;
    MathLib_Init();
    for(int test=0;test<10000;++test)
    {
        matrix3x4_t a;
        for(int row=0;row<3;++row)
        {
            for(int col=0;col<=row;++col)a[row][col]=a[col][row]=Random();
            a[row][3]=Random();
        }
        if(test<20)
        {
            for(int row=0;row<3;++row)for(int col=0;col<3;++col)
                a[row][col]=row==col ? float(test%5) : 0;
        }
        Vector eigenvalues;
        Quaternion q=Diagonalizer(a,eigenvalues);
        double x=q.x,y=q.y,z=q.z,w=q.w;
        double r[3][3]={{1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)},
            {2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x)},
            {2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)}};
        double scale=1;
        for(int row=0;row<3;++row)for(int col=0;col<3;++col)scale+=std::fabs(a[row][col]);
        if(std::fabs(x*x+y*y+z*z+w*w-1)>1e-5)return 2;
        for(int col=0;col<3;++col)for(int row=0;row<3;++row)
        {
            double residual=-r[row][col]*eigenvalues[col];
            for(int k=0;k<3;++k)residual+=a[row][k]*r[k][col];
            if(!std::isfinite(residual) || std::fabs(residual)>0.001*scale)return 3;
        }
        if(std::fwrite(&q,16,1,out)!=1 || std::fwrite(&eigenvalues,12,1,out)!=1)return 4;
    }
    if(std::fclose(out))return 5;
    std::puts("Eigen: 10000 symmetric matrices, quaternion norm and double-precision eigenpair residuals passed.");
    return 0;
}
