#include "mathlib/polygon.h"
#include "mathlib/mathlib.h"
#include <cstdio>
#include <cmath>

bool LineSegmentIntersectsPolygon(const CUtlVector<Vector> &,const Vector &,const Vector &,
    const Vector &,const SubPolygon_t &,float *,Vector *,Vector *,int *);
void FindLineSegmentIntersectingDiagonal(const CUtlVector<Vector> &,const Vector &,
    const CUtlVector<SubPolygon_t> &,const Vector &,const Vector &,Vector *,Vector *,int *,int *);
static unsigned state=0x128abc65;
static float Random() {state=1664525*state+1013904223;return float(state>>8)/16777216.0f;}
static Vector Transform(const Vector &p,int axis)
{
    return axis==0?Vector(p.z+4,p.x+8,p.y-8):axis==1?Vector(p.y-8,p.z+4,p.x+8):Vector(p.x+8,p.y-8,p.z+4);
}
static bool HasUndefinedReferenceEdge(const CUtlVector<Vector> &points,const SubPolygon_t &polygon,
    const Vector &start,const Vector &end)
{
    for(int i=0;i<polygon.m_Indices.Count();++i)
    {
        float t,u;
        if(!CalcLineToLineIntersectionSegment(start,end,
            SubPolygon_t::GetPoint(points,polygon.GetVertexIndex(i-1)),
            SubPolygon_t::GetPoint(points,polygon.GetVertexIndex(i)),nullptr,nullptr,&t,&u))return true;
    }
    return false;
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
#ifdef TEST_SOURCE_BOUNDARIES
    // The archive leaves these failed solver outputs undefined. Check the
    // native contract directly instead of comparing uninitialized oracle data.
    for(int degenerate=0;degenerate<2;++degenerate)
    {
        CUtlVector<Vector> points;
        points.AddToTail(Vector(0,0,0));points.AddToTail(Vector(0,1,0));points.AddToTail(Vector(1,0,0));
        CUtlVector<SubPolygon_t> holes;holes.AddToTail();
        for(int i=0;i<3;++i)holes[0].m_Indices.AddToTail(degenerate?0:i);
        Vector a(91,92,93),b(94,95,96),start(.2f,.2f,0),end=degenerate?Vector(2,2,0):start;
        float time=98;int vertex=97,hole=96;
        if(LineSegmentIntersectsPolygon(points,Vector(0,0,1),start,end,holes[0],&time,&a,&b,&vertex))return 11;
        if(time!=2 || vertex!=97 || a!=Vector(91,92,93) || b!=Vector(94,95,96))return 12;
        FindLineSegmentIntersectingDiagonal(points,Vector(0,0,1),holes,start,end,&a,&b,&hole,&vertex);
        if(hole!=-1 || vertex!=97 || a!=Vector(91,92,93) || b!=Vector(94,95,96))return 13;
    }
    puts("Source hardening: zero-length diagonal and degenerate polygon preserve outputs and report no intersection.");
#endif
    for(int test=0;test<5000;++test)
    {
        int axis=test%3;
        Vector normal(axis==0?1.0f:0.0f,axis==1?1.0f:0.0f,axis==2?1.0f:0.0f);
        CUtlVector<Vector> points;
        CUtlVector<SubPolygon_t> holes;
        for(int hole=0;hole<3;++hole)
        {
            holes.AddToTail();int count=3+(test+hole)%6;
            float radius=.5f+Random()*2,phase=Random()*6;
            for(int i=0;i<count;++i)
            {
                float angle=phase+float(i)*6.28318530718f/count;
                holes[hole].m_Indices.AddToTail(points.Count());
                points.AddToTail(Transform(Vector(cosf(angle)*radius+hole*5,sinf(angle)*radius,0),axis));
            }
        }
        Vector start=Transform(Vector(Random()*20-5,Random()*10-5,0),axis);
        Vector end=Transform(Vector(Random()*20-5,Random()*10-5,0),axis);
        int undefined=HasUndefinedReferenceEdge(points,holes[0],start,end)?1:0;
        if(test%13!=0)for(int i=0;i<holes.Count();++i)
            if(HasUndefinedReferenceEdge(points,holes[i],start,end))undefined|=2;
        Vector a(91,92,93),b(94,95,96),c(81,82,83),d(84,85,86);
        int vertex=97,hole=87,holeVertex=88;float time=98;
        bool hit=LineSegmentIntersectsPolygon(points,normal,start,end,holes[0],&time,&a,&b,&vertex);
        if(hit && (vertex<0 || vertex>=holes[0].m_Indices.Count() || time<-.001f || time>1.001f))return 4;
        if(!hit && (time!=2 || vertex!=97 || a.x!=91 || b.x!=94))return 5;
        if(test%13==0)holes.RemoveAll();
        FindLineSegmentIntersectingDiagonal(points,normal,holes,start,end,&c,&d,&hole,&holeVertex);
        if(hole>=0 && (hole>=holes.Count() || holeVertex<0 || holeVertex>=holes[hole].m_Indices.Count()))return 6;
        if(hole<0 && (holeVertex!=88 || c.x!=81 || d.x!=84))return 7;
        float record[18]={float(hit),time,a.x,a.y,a.z,b.x,b.y,b.z,float(vertex),
            c.x,c.y,c.z,d.x,d.y,d.z,float(hole),float(holeVertex),float(undefined)};
        for(float value:record)if(!std::isfinite(value))return 8;
        if(fwrite(record,sizeof(record),1,out)!=1)return 9;
    }
    if(fclose(out))return 10;
    puts("Polygon intersection: 5000 multi-hole fixtures; time bounds, indices and untouched-output checks passed.");
}
