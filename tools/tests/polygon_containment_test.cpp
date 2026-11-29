#include <cstdint>
#include "mathlib/polygon.h"
#include <cstdio>
#include <cmath>

bool IsPointInPolygon(const CUtlVector<Vector> &, const SubPolygon_t &, const Vector &, const Vector &);
bool PointsInsideConvexArea(const CUtlVector<Vector> &, const SubPolygon_t &, const Vector &, int, int, const SubPolygon_t &);

static uint32_t state=0x67ba1289;
static float Random() {state=1664525*state+1013904223;return float(state>>8)/16777216.0f;}
static Vector Transform(Vector p,int axis,float offset)
{
    p+=Vector(offset,offset,offset);
    return axis==0?Vector(p.z,p.x,p.y):axis==1?Vector(p.y,p.z,p.x):p;
}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int test=0;test<5000;++test)
    {
        CUtlVector<Vector> points;
        SubPolygon_t polygon,remaining;
        int count=3+test%10,axis=test%3;
        float radius=0.1f+Random()*20,offset=(test%7==0)?512.0f:0.0f;
        Vector normal(axis==0?1.0f:0.0f,axis==1?1.0f:0.0f,axis==2?1.0f:0.0f);
        for(int i=0;i<count;++i) {
            float angle=-float(i)*6.28318530718f/count;
            points.AddToTail(Transform(Vector(cosf(angle)*radius,sinf(angle)*radius,0),axis,offset));
            // Exercise the documented index wrapping, including negative indices.
            polygon.m_Indices.AddToTail(i);
        }
        Vector center=Transform(Vector(0,0,0),axis,offset);
        if(!IsPointInPolygon(points,polygon,normal,center))return 4;
        if(IsPointInPolygon(points,polygon,normal,Transform(Vector(radius*3,0,0),axis,offset)))return 5;
        Vector query=Transform(Vector((Random()*4-2)*radius,(Random()*4-2)*radius,Random()*8-4),axis,offset);
        if(test%4==0)query=points[test%count];
        if(test%4==1)query=points[test%count]+Vector((Random()-.5f)*.04f,(Random()-.5f)*.04f,(Random()-.5f)*.04f);
        points.AddToTail(query);
        for(int i=0;i<count+1;++i)remaining.m_Indices.AddToTail(i);
        for(int i=0;i<count;++i)polygon.m_Indices[i]+=(test%3-1)*points.Count();
        if(PointsInsideConvexArea(points,remaining,normal,0,count,polygon))return 6;
        int first=(test*7)%(count+1)-(count+1),end=(test*11)%(count+1)+(count+1);
        float record[2]={float(IsPointInPolygon(points,polygon,normal,query)),
            float(PointsInsideConvexArea(points,remaining,normal,first,end,polygon))};
        if(fwrite(record,sizeof(record),1,out)!=1)return 7;
    }
    if(fclose(out))return 8;
    puts("Polygon containment: 5000 cases, center/exterior and duplicate exclusion invariants passed.");
}
