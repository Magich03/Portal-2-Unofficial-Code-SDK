#include <windows.h>
#include "mathlib/polygon.h"
#include <cstdio>
#include <cmath>
#include <vector>

static double Area(const CUtlVector<Vector> &points,const SubPolygon_t &polygon)
{
    double area=0;
    for(int i=0;i<polygon.m_Indices.Count();++i) {
        const Vector &a=points[polygon.GetVertexIndex(i)],&b=points[polygon.GetVertexIndex(i+1)];
        area+=double(a.x)*b.y-double(a.y)*b.x;
    }
    return area*0.5;
}
static bool Convex(const CUtlVector<Vector> &points,const SubPolygon_t &polygon)
{
    for(int i=0;i<polygon.m_Indices.Count();++i) {
        const Vector &a=points[polygon.GetVertexIndex(i-1)],&b=points[polygon.GetVertexIndex(i)],&c=points[polygon.GetVertexIndex(i+1)];
        double cross=(double(a.x)-b.x)*(double(c.y)-b.y)-(double(a.y)-b.y)*(double(c.x)-b.x);
        if(cross < -1e-6)return false;
    }
    return true;
}
static void Dump(const char *label,const SubPolygon_t &polygon)
{
    printf("%s",label);
    for(int i=0;i<polygon.m_Indices.Count();++i)printf(" %d",polygon.m_Indices[i]);
    puts("");
}
int main()
{
    SetErrorMode(0x8003);setvbuf(stdout,nullptr,_IONBF,0);
    const std::vector<std::vector<Vector>> shapes={
        {Vector(0,0,0),Vector(0,3,0),Vector(3,0,0)},
        {Vector(0,0,0),Vector(0,4,0),Vector(4,4,0),Vector(4,0,0)},
        {Vector(0,0,0),Vector(0,4,0),Vector(1,4,0),Vector(1,1,0),Vector(4,1,0),Vector(4,0,0)},
        {Vector(0,0,0),Vector(0,5,0),Vector(5,5,0),Vector(5,0,0),Vector(4,0,0),Vector(4,4,0),Vector(1,4,0),Vector(1,0,0)},
        {Vector(0,0,0),Vector(0,4,0),Vector(2,4,0),Vector(4,4,0),Vector(4,0,0)},
        {Vector(0,0,0),Vector(0,6,0),Vector(6,6,0),Vector(6,0,0),Vector(2,2,0),Vector(4,2,0),Vector(4,4,0),Vector(2,4,0)}
    };
    for(int shape=0;shape<int(shapes.size());++shape)for(int steps=0;steps<2;++steps)
    {
        CUtlVector<Vector> points;
        for(const Vector &p:shapes[shape])points.AddToTail(p);
        SubPolygon_t remaining;
        int outer=shape==5?4:points.Count();
        for(int i=0;i<outer;++i)remaining.m_Indices.AddToTail(i);
        CUtlVector<SubPolygon_t> holes,partitions;
        double expected=Area(points,remaining);
        if(shape==5) {
            int h=holes.AddToTail();for(int i=4;i<8;++i)holes[h].m_Indices.AddToTail(i);
            expected+=Area(points,holes[h]);
        }
        printf("case %d %d\n",shape,steps);
        if(!steps)DecomposePolygon(points,Vector(0,0,1),&remaining,&holes,&partitions);
        else {
            int first=0,iteration=0,active=-1;
            while(remaining.m_Indices.Count()>=3) {
                if(++iteration>100)return 10;
                if(active<0)active=partitions.AddToTail();
                DecomposePolygon_Step(points,Vector(0,0,1),&holes,&partitions[active],&remaining,&first);
                printf("step %d %d %d\n",iteration,first,holes.Count());
                Dump("new",partitions[active]);Dump("remaining",remaining);
                if(partitions[active].m_Indices.Count()>=3)active=-1;
                else partitions[active].m_Indices.RemoveAll();
            }
        }
        double actual=0;
        for(int i=0;i<partitions.Count();++i) {
            Dump("partition",partitions[i]);
            for(int j=0;j<partitions[i].m_Indices.Count();++j)
                if(partitions[i].m_Indices[j]<0 || partitions[i].m_Indices[j]>=points.Count())return 11;
            if(!Convex(points,partitions[i]))return 12;
            actual+=Area(points,partitions[i]);
        }
        printf("result %d %d %d %.8g %.8g\n",partitions.Count(),remaining.m_Indices.Count(),holes.Count(),expected,actual);
        if(std::fabs(expected-actual)>1e-6)return 13;
    }
    puts("passed");
}
