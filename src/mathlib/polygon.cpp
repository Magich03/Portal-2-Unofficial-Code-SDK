#include "mathlib/polygon.h"
#include "mathlib/mathlib.h"

static Vector PolygonTurn(const Vector &previous, const Vector &current, const Vector &next)
{
    Vector a(previous.x-current.x,previous.y-current.y,previous.z-current.z);
    Vector b(next.x-current.x,next.y-current.y,next.z-current.z);
    return Vector(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);
}

bool IsConcave(const Vector &previous, const Vector &current, const Vector &next, const Vector &normal)
{
    Vector turn=PolygonTurn(previous,current,next);
    return (normal.z*turn.z+normal.y*turn.y)+normal.x*turn.x < 0;
}

bool IsConcave(const Vector *vertices, int count, int index, const Vector &normal)
{
    return IsConcave(vertices[(index+count-1)%count],vertices[index],vertices[(index+1)%count],normal);
}

bool IsConcave(const Vector *vertices, int count, const Vector &normal)
{
    Vector previous=vertices[count-2], current=vertices[count-1];
    for(int index=0;index<count;++index)
    {
        Vector turn=PolygonTurn(previous,current,vertices[index]);
        // The whole-polygon entry point evaluates Y before Z.
        if((normal.y*turn.y+normal.z*turn.z)+normal.x*turn.x < 0)return true;
        previous=current; current=vertices[index];
    }
    return false;
}

bool IsPointInPolygonPrism(const Vector *vertices, int count, const Vector &point,
    float tolerance, float *distance)
{
    Vector normal=PolygonTurn(vertices[0],vertices[1],vertices[2]);
    Vector previous=vertices[count-1];
    for(int index=0;index<count;++index)
    {
        const Vector &current=vertices[index];
        // Retain the reference's offset-point subtraction: algebraically reducing
        // this to edge x normal changes rounding for translated polygons.
        Vector raised(previous.x+normal.x,previous.y+normal.y,previous.z+normal.z);
        Vector side=PolygonTurn(previous,current,raised);
        float z=(point.z-current.z)*side.z;
        float y=(point.y-current.y)*side.y;
        float x=(point.x-current.x)*side.x;
        if((z+y)+x > tolerance)return false;
        previous=current;
    }
    if(distance)
    {
        VectorNormalize(normal);
        *distance=((point.z-vertices[0].z)*normal.z+(point.y-vertices[0].y)*normal.y)
            +(point.x-vertices[0].x)*normal.x;
    }
    return true;
}

// Remove admissible vertices in input order, retaining the last accepted
// predecessor when consecutive vertices are removed. The threshold is strict.
void SimplifyPolygon(CUtlVector<Vector> *points, const Vector &normal, float maxDeviation)
{
    int count = points->Count();
    if(count < 3) return;
    Vector previous = (*points)[count-1], current = (*points)[0];
    for(int index=0; index<count; ++index)
    {
        Vector next = (*points)[(index+1)%count];
        Vector turn = PolygonTurn(previous,current,next);
        float area = ((normal.z*turn.z + normal.y*turn.y) + normal.x*turn.x)*0.5f;
        if(area >= 0.0f && area < maxDeviation)
        {
            points->Remove(index);
            --count;
            --index;
        }
        else previous = current;
        current = next;
    }
}
