#include "polygon_internal.h"
#include "mathlib/mathlib.h"

static inline float PolygonDot(const Vector &a,const Vector &b)
{
    return (a.z*b.z+a.y*b.y)+a.x*b.x;
}

bool LineSegmentIntersectsPolygon(const CUtlVector<Vector> &points,const Vector &normal,
    const Vector &start,const Vector &end,const SubPolygon_t &polygon,float *lowestTime,
    Vector *edgeStart,Vector *edgeEnd,int *vertexIndex)
{
    *lowestTime=2.0f;
    Vector previous=SubPolygon_t::GetPoint(points,polygon.GetVertexIndex(-1));
    Vector direction=end-start;
    Vector side(direction.y*normal.z-direction.z*normal.y,
                direction.z*normal.x-direction.x*normal.z,
                direction.x*normal.y-direction.y*normal.x);
    bool found=false;
    for(int i=0;i<polygon.m_Indices.Count();++i)
    {
        const Vector &current=SubPolygon_t::GetPoint(points,polygon.GetVertexIndex(i));
        float alongDiagonal,alongEdge;
        bool valid=CalcLineToLineIntersectionSegment(start,end,previous,current,
            nullptr,nullptr,&alongDiagonal,&alongEdge);
        // Do not consume undefined parameters for parallel/degenerate lines.
        // The remaining bounds and strict nearest-hit selection follow the
        // compiled Portal 2 routine, including its unbounded edge parameter.
        if(valid && alongDiagonal>=-0.001f && alongDiagonal<=1.001f &&
            alongEdge>=-0.001f && alongDiagonal<*lowestTime && alongEdge>0.001f)
        {
            *lowestTime=alongDiagonal;
            *edgeStart=previous;
            *edgeEnd=current;
            *vertexIndex=PolygonDot(current-start,side)>PolygonDot(previous-start,side)
                ? i : (i+polygon.m_Indices.Count()-1)%polygon.m_Indices.Count();
            found=true;
        }
        previous=current;
    }
    return found;
}

void FindLineSegmentIntersectingDiagonal(const CUtlVector<Vector> &points,const Vector &normal,
    const CUtlVector<SubPolygon_t> &holes,const Vector &start,const Vector &end,
    Vector *edgeStart,Vector *edgeEnd,int *holeIndex,int *vertexIndex)
{
    *holeIndex=-1;
    float lowestTime=2.0f;
    for(int i=0;i<holes.Count();++i)
    {
        float time;
        Vector a,b;
        int vertex;
        if(LineSegmentIntersectsPolygon(points,normal,start,end,holes[i],&time,&a,&b,&vertex)
            && time<lowestTime)
        {
            lowestTime=time;
            *edgeStart=a;
            *edgeEnd=b;
            *holeIndex=i;
            *vertexIndex=vertex;
        }
    }
}
