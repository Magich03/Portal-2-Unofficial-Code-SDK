#include "raytrace.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

static unsigned seed=8452;
static float number() { seed=seed*1664525u+1013904223u;return (int(seed%161)-80)*0.125f; }
static void check(bool ok) { if(!ok) { std::fprintf(stderr,"Triangle reconstruction failed\n");std::exit(2); } }
int main(int argc,char **argv)
{
    if(argc!=2)return 1;FILE *out=std::fopen(argv[1],"wb");if(!out)return 1;
    for(int test=0;test<10000;++test)
    {
        CacheOptimizedTriangle triangle={};
        auto &data=triangle.m_Data.m_IntersectData;
        int dropped=test%3,x=(dropped+1)%3,y=(dropped+2)%3;
        data.m_nCoordSelect0=x;data.m_nCoordSelect1=y;
        float *edge=data.m_ProjectedEdgeEquations;
        do { for(int i=0;i<6;++i) edge[i]=number(); }
        while(std::fabs(edge[0]*edge[4]-edge[3]*edge[1])<0.5f);
        float normal[3]={number(),number(),number()};normal[dropped]=(test%2?1.0f:-1.0f);
        data.m_flNx=normal[0];data.m_flNy=normal[1];data.m_flNz=normal[2];data.m_flD=number();
        Vector vertices[3];triangle.ExtractVerticesFromIntersectionFormat(vertices[0],vertices[1],vertices[2]);
        for(int v=0;v<3;++v)
        {
            // Independent double residuals of both edge equations and the plane.
            double e0=double(edge[0])*vertices[v][x]+double(edge[1])*vertices[v][y]+edge[2];
            double e1=double(edge[3])*vertices[v][x]+double(edge[4])*vertices[v][y]+edge[5];
            double plane=0,scale=1;
            for(int a=0;a<3;++a) {plane+=double(normal[a])*vertices[v][a];scale+=std::fabs(double(normal[a])*vertices[v][a]);}
            check(std::fabs(e0-(v==2?1:0))<0.002);
            check(std::fabs(e1-(v==0?1:0))<0.002);
            check(std::fabs(plane-data.m_flD)<1e-6*scale);
            check(std::fwrite(vertices[v].Base(),sizeof(float),3,out)==3);
        }
    }
    for(int test=0;test<1000;++test)
    {
        CacheOptimizedTriangle triangle={};
        Vector original[3];
        int x=test%3,y=(x+1)%3,z=(x+2)%3;
        Vector origin(number(),number(),number());
        original[0]=original[1]=original[2]=origin;
        float extent=std::fabs(number())+1;
        original[1][x]+=extent;original[1][z]+=extent*0.25f;
        original[2][y]+=extent;original[2][z]-=extent*0.5f;
        if(test%2) {Vector tmp=original[1];original[1]=original[2];original[2]=tmp;}
        for(int v=0;v<3;++v) triangle.Vertex(v)=original[v];
        triangle.ChangeIntoIntersectionFormat();
        Vector recovered[3];triangle.ExtractVerticesFromIntersectionFormat(recovered[0],recovered[1],recovered[2]);
        for(int v=0;v<3;++v)for(int axis=0;axis<3;++axis)
            check(std::fabs(recovered[v][axis]-original[v][axis])<0.001f);
    }
    std::fclose(out);std::puts("10000 reference reconstructions and 1000 conversion/reconstruction round trips passed");
}
