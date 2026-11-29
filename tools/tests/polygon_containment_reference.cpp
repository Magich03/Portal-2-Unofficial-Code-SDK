// Test-only entry points for private, register-optimized archive functions.
// The runner verifies the reference image hash before supplying its path.
#include <windows.h>
#include <cstdlib>
#include "mathlib/polygon.h"

static unsigned char *Image()
{
    static HMODULE image=LoadLibraryA(std::getenv("PORTAL2_POLYGON_REFERENCE_IMAGE"));
    if(!image)std::abort();
    return reinterpret_cast<unsigned char *>(image);
}

bool IsPointInPolygon(const CUtlVector<Vector> &points,const SubPolygon_t &polygon,
    const Vector &normal,const Vector &point)
{
    void *entry=Image()+44240;
    bool result;
    __asm {
        push point
        push normal
        mov ecx,points
        mov eax,polygon
        call entry
        add esp,8
        mov result,al
    }
    return result;
}

bool PointsInsideConvexArea(const CUtlVector<Vector> &points,const SubPolygon_t &remaining,
    const Vector &normal,int first,int end,const SubPolygon_t &partition)
{
    void *entry=Image()+44768;
    bool result;
    __asm {
        push partition
        push end
        push normal
        push points
        mov ecx,remaining
        mov eax,first
        call entry
        add esp,16
        mov result,al
    }
    return result;
}

bool LineSegmentIntersectsPolygon(const CUtlVector<Vector> &points,const Vector &normal,
    const Vector &start,const Vector &end,const SubPolygon_t &polygon,float *lowestTime,
    Vector *edgeStart,Vector *edgeEnd,int *vertexIndex)
{
    void *entry=Image()+45248;
    bool result;
    __asm {
        push esi
        push vertexIndex
        push edgeEnd
        push edgeStart
        push lowestTime
        push polygon
        push end
        push normal
        push points
        mov esi,start
        call entry
        add esp,32
        pop esi
        mov result,al
    }
    return result;
}

void FindLineSegmentIntersectingDiagonal(const CUtlVector<Vector> &points,const Vector &normal,
    const CUtlVector<SubPolygon_t> &holes,const Vector &start,const Vector &end,
    Vector *edgeStart,Vector *edgeEnd,int *holeIndex,int *vertexIndex)
{
    typedef void (__cdecl *Function)(const CUtlVector<Vector> &,const Vector &,
        const CUtlVector<SubPolygon_t> &,const Vector &,const Vector &,Vector *,Vector *,int *,int *);
    reinterpret_cast<Function>(Image()+46080)(points,normal,holes,start,end,edgeStart,edgeEnd,holeIndex,vertexIndex);
}
