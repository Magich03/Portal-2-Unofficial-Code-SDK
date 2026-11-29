#include "mathlib/polygon.h"
#include "mathlib/quadric.h"
#include <vector>

namespace {
CQuadricError PolygonVertexQuadric(const CUtlVector<Vector> &points,int index,const Vector &normal)
{
    const int count=points.Count();
    const Vector &current=points[index];
    Vector raised=current+normal;
    CQuadricError result,edge;
    float distance=-((current.z*normal.z+current.y*normal.y)+current.x*normal.x);
    result.InitFromPlane(normal,distance,1.0f);
    edge.InitFromTriangle(points[(index+count-1)%count],current,raised,0.0f);
    result+=edge;
    edge.InitFromTriangle(points[(index+1)%count],current,raised,0.0f);
    result+=edge;
    return result;
}
}

void SimplifyPolygonQEM(CUtlVector<Vector> *points,const Vector &normal,
                       float maximumSquaredError,bool optimalPlacement)
{
    if(points->Count()<3)return;
    std::vector<CQuadricError> quadrics;
    quadrics.reserve(points->Count());
    for(int i=0;i<points->Count();++i)quadrics.push_back(PolygonVertexQuadric(*points,i,normal));
    // The reference keeps at least four vertices, visits edges in input order,
    // and accepts only strictly smaller error (first candidate wins ties).
    while(points->Count()>4)
    {
        int best=-1,count=points->Count();
        float minimum=maximumSquaredError;
        Vector position;
        for(int i=0;i<count;++i)
        {
            int next=(i+1)%count;
            CQuadricError combined=quadrics[i]+quadrics[next];
            auto consider=[&](const Vector &candidate) {
                float error=combined.ComputeError(candidate);
                if(error<minimum){minimum=error;best=i;position=candidate;}
            };
            if(optimalPlacement)consider(combined.SolveForMinimumError());
            else {consider((*points)[i]);consider((*points)[next]);}
        }
        if(best<0)break;
        (*points)[best]=position;
        int removed=(best+1)%count;
        points->Remove(removed);
        quadrics.erase(quadrics.begin()+removed);
        if(removed<best)--best;
        count=points->Count();
        for(int index : {(best+count-1)%count,best,(best+1)%count})
            quadrics[index]=PolygonVertexQuadric(*points,index,normal);
    }
}
