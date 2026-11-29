#include "polygon_internal.h"

static inline const Vector &Point(const CUtlVector<Vector> &points,const SubPolygon_t &polygon,int index)
{
    return SubPolygon_t::GetPoint(points,polygon.GetVertexIndex(index));
}

static inline bool Concave(const Vector &previous,const Vector &current,const Vector &next,
    const Vector &normal,bool closureOrder=false)
{
    Vector a=previous-current,b=next-current;
    Vector turn(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);
    // The compiled backward closure tests accumulate Z/X/Y; all other
    // decomposition turns accumulate Y/Z/X.
    return closureOrder ? (turn.z*normal.z+turn.x*normal.x)+turn.y*normal.y<0
        : (turn.y*normal.y+turn.z*normal.z)+turn.x*normal.x<0;
}

static int Wrap(int index,int count)
{
    index%=count;
    return index<0?index+count:index;
}

// Retarget the diagonal to the selected hole vertex until it reaches that
// hole without another hole intercepting it.
static void ResolveHole(const CUtlVector<Vector> &points,const Vector &normal,
    const CUtlVector<SubPolygon_t> &holes,const Vector &start,int &hole,int &vertex)
{
    while(hole>=0)
    {
        int previous=hole;
        Vector end=Point(points,holes[hole],vertex),a,b;
        FindLineSegmentIntersectingDiagonal(points,normal,holes,start,end,&a,&b,&hole,&vertex);
        if(hole==previous)break;
    }
}

void DecomposePolygon_Step(const CUtlVector<Vector> &points,const Vector &normal,
    CUtlVector<SubPolygon_t> *holes,SubPolygon_t *partition,SubPolygon_t *remaining,int *first)
{
    const int count=remaining->m_Indices.Count();
    for(int i=0;i<count;++i)
    {
        int index=*first+i;
        if(Concave(Point(points,*remaining,index-1),Point(points,*remaining,index),
            Point(points,*remaining,index+1),normal))
        {
            *first=Wrap(index,count);
            break;
        }
    }

    for(int attempt=0;attempt<2;++attempt)
    {
        bool forward=attempt==0;
        partition->m_Indices.RemoveAll();
        partition->m_Indices.AddToTail(remaining->GetVertexIndex(*first-(forward?0:1)));
        partition->m_Indices.AddToTail(remaining->GetVertexIndex(*first+(forward?1:0)));
        int next=*first+(forward?2:-2);
        while(partition->m_Indices.Count()<count)
        {
            const Vector &candidate=Point(points,*remaining,next);
            const Vector &head=Point(points,*partition,0),&tail=Point(points,*partition,-1);
            bool invalid;
            if(forward)
                invalid=Concave(Point(points,*partition,-2),tail,candidate,normal) ||
                    Concave(tail,candidate,head,normal) ||
                    Concave(candidate,head,Point(points,*partition,1),normal);
            else
                invalid=Concave(candidate,head,Point(points,*partition,1),normal) ||
                    Concave(tail,candidate,head,normal,true) ||
                    Concave(Point(points,*partition,-2),tail,candidate,normal,true);
            if(invalid)break;
            if(forward)partition->m_Indices.AddToTail(remaining->GetVertexIndex(next));
            else partition->m_Indices.AddToHead(remaining->GetVertexIndex(next));
            next+=forward?1:-1;
        }

        const int scanFirst=forward?next:*first+1;
        const int scanEnd=forward?*first:next+1;
        while(partition->m_Indices.Count()>=3 &&
            PointsInsideConvexArea(points,*remaining,normal,scanFirst,scanEnd,*partition))
        {
            partition->m_Indices.Remove(forward?partition->m_Indices.Count()-1:0);
            next+=forward?-1:1;
        }
        if(partition->m_Indices.Count()<3)continue;

        Vector start=Point(points,*partition,-1),end=Point(points,*partition,0),a,b;
        int hole=-1,vertex=0;
        FindLineSegmentIntersectingDiagonal(points,normal,*holes,start,end,&a,&b,&hole,&vertex);
        if(hole>=0)ResolveHole(points,normal,*holes,start,hole,vertex);
        if(hole<0)
        {
            for(int i=0;i<holes->Count();++i)
            {
                const Vector &inside=Point(points,(*holes)[i],0);
                if(!IsPointInPolygon(points,*partition,normal,inside))continue;
                FindLineSegmentIntersectingDiagonal(points,normal,*holes,start,inside,&a,&b,&hole,&vertex);
                if(hole>=0)ResolveHole(points,normal,*holes,start,hole,vertex);
                break;
            }
        }
        if(hole<0)
        {
            int remove=Wrap((forward?*first:next+1)+1,remaining->m_Indices.Count());
            for(int i=1;i<partition->m_Indices.Count()-1;++i)
            {
                remove%=remaining->m_Indices.Count();
                remaining->m_Indices.Remove(remove);
            }
            *first=remove%remaining->m_Indices.Count();
            return;
        }

        // Splice the hole into the boundary, duplicating both ends of the
        // bridge so the resulting index loop retains the hole's winding.
        int insert=Wrap(forward?next-1:*first,remaining->m_Indices.Count());
        int boundaryVertex=remaining->m_Indices[insert];
        const SubPolygon_t &selected=(*holes)[hole];
        for(int i=0;i<selected.m_Indices.Count();++i)
            remaining->m_Indices.InsertBefore(++insert,selected.GetVertexIndex(vertex+i));
        remaining->m_Indices.InsertBefore(++insert,selected.GetVertexIndex(vertex));
        remaining->m_Indices.InsertBefore(++insert,boundaryVertex);
        partition->m_Indices.RemoveAll();
        holes->Remove(hole);
        return;
    }
    *first=Wrap(*first+1,count);
}
