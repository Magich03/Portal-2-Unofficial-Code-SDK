#include "mathlib/polygon.h"
#include <cstdio>
#include <cmath>
#include <vector>

static unsigned state=0x189abc72;
static float Random() {state=1664525*state+1013904223;return float(state>>8)/16777216.0f;}
struct Point2 {double x,y;};
static double Turn(Point2 a,Point2 b,Point2 c) {return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
static double Area(const std::vector<Point2> &points,const SubPolygon_t &p)
{
    double area=0;
    for(int i=0;i<p.m_Indices.Count();++i) {
        Point2 a=points[p.GetVertexIndex(i)],b=points[p.GetVertexIndex(i+1)];
        area+=a.x*b.y-a.y*b.x;
    }
    return area*.5;
}
static Point2 Center(const std::vector<Point2> &points,const SubPolygon_t &p)
{
    Point2 c={0,0};
    for(int i=0;i<p.m_Indices.Count();++i) {c.x+=points[p.GetVertexIndex(i)].x;c.y+=points[p.GetVertexIndex(i)].y;}
    c.x/=p.m_Indices.Count();c.y/=p.m_Indices.Count();return c;
}
static bool StrictlyInside(const std::vector<Point2> &points,const SubPolygon_t &p,Point2 q)
{
    for(int i=0;i<p.m_Indices.Count();++i)
        if(Turn(points[p.GetVertexIndex(i)],points[p.GetVertexIndex(i+1)],q)>=-1e-8)return false;
    return true;
}
static bool Crosses(Point2 a,Point2 b,Point2 c,Point2 d)
{
    double u=Turn(a,b,c),v=Turn(a,b,d),w=Turn(c,d,a),x=Turn(c,d,b);
    return ((u>1e-8 && v<-1e-8)||(v>1e-8 && u<-1e-8)) &&
        ((w>1e-8 && x<-1e-8)||(x>1e-8 && w<-1e-8));
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int test=0;test<1000;++test)
    {
        CUtlVector<Vector> points;
        std::vector<Point2> planar;
        int count=3+test%16,axis=test%3;
        for(int i=0;i<count;++i)
        {
            float angle=-float(i)*6.28318530718f/count;
            float radius=test%4==0?5.0f:1.0f+Random()*8;
            float x=32+cosf(angle)*radius,y=-16+sinf(angle)*radius;
            planar.push_back({x,y});
            points.AddToTail(axis==0?Vector(2,x,y):axis==1?Vector(y,2,x):Vector(x,y,2));
        }
        Vector normal(axis==0?1.0f:0,axis==1?1.0f:0,axis==2?1.0f:0);
        SubPolygon_t original,remaining;
        for(int i=0;i<count;++i) {original.m_Indices.AddToTail(i);remaining.m_Indices.AddToTail(i);}
        CUtlVector<SubPolygon_t> holes,parts,full;
        int first=test%count,initialFirst=first,steps=0,active=-1;
        while(remaining.m_Indices.Count()>=3)
        {
            if(++steps>count*count)return 4;
            if(active<0)active=parts.AddToTail();
            DecomposePolygon_Step(points,normal,&holes,&parts[active],&remaining,&first);
            if(parts[active].m_Indices.Count()>=3)active=-1;
            else parts[active].m_Indices.RemoveAll();
        }
        double expected=Area(planar,original),actual=0;
        for(int i=0;i<parts.Count();++i)
        {
            const SubPolygon_t &p=parts[i];
            if(p.m_Indices.Count()<3 || p.m_Indices.Count()>count)return 5;
            for(int j=0;j<p.m_Indices.Count();++j)
                if(p.m_Indices[j]<0 || p.m_Indices[j]>=count)return 6;
            for(int j=0;j<p.m_Indices.Count();++j)
                if(Turn(planar[p.GetVertexIndex(j-1)],planar[p.GetVertexIndex(j)],planar[p.GetVertexIndex(j+1)])>1e-8)return 7;
            actual+=Area(planar,p);
            for(int k=0;k<i;++k)
            {
                const SubPolygon_t &q=parts[k];
                if(StrictlyInside(planar,p,Center(planar,q)) || StrictlyInside(planar,q,Center(planar,p)))return 8;
                for(int a=0;a<p.m_Indices.Count();++a)for(int b=0;b<q.m_Indices.Count();++b)
                    if(Crosses(planar[p.GetVertexIndex(a)],planar[p.GetVertexIndex(a+1)],
                        planar[q.GetVertexIndex(b)],planar[q.GetVertexIndex(b+1)]))return 9;
            }
        }
        if(std::fabs(actual-expected)>1e-6)return 10;
        // The full API starts at zero. Check it against the incremental result
        // on cases that also started at zero, after bounded step termination.
        if(initialFirst==0)
        {
            DecomposePolygon(points,normal,&original,&holes,&full);
            if(full.Count()!=parts.Count())return 11;
            for(int i=0;i<parts.Count();++i)
            {
                if(full[i].m_Indices.Count()!=parts[i].m_Indices.Count())return 12;
                for(int j=0;j<parts[i].m_Indices.Count();++j)
                    if(full[i].m_Indices[j]!=parts[i].m_Indices[j])return 13;
            }
        }
        int record[364]={};record[0]=steps;record[1]=parts.Count();record[2]=remaining.m_Indices.Count();record[3]=first;
        if(parts.Count()>18 || remaining.m_Indices.Count()>18)return 14;
        for(int i=0;i<remaining.m_Indices.Count();++i)record[4+i]=remaining.m_Indices[i];
        for(int i=0;i<parts.Count();++i)
        {
            record[22+19*i]=parts[i].m_Indices.Count();
            for(int j=0;j<parts[i].m_Indices.Count();++j)record[23+19*i+j]=parts[i].m_Indices[j];
        }
        if(fwrite(record,sizeof(record),1,out)!=1)return 15;
    }
    if(fclose(out))return 16;
    puts("Decomposition: 1000 radial polygons; bounded steps, convexity, area and nonoverlap checks passed.");
}
