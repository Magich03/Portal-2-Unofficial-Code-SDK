#include "mathlib/polygon.h"

void DecomposePolygon(const CUtlVector<Vector> &points, const Vector &normal,
    SubPolygon_t *original, CUtlVector<SubPolygon_t> *holes, CUtlVector<SubPolygon_t> *partitions)
{
    int first = 0;
    SubPolygon_t *partition = nullptr;
    while(original->m_Indices.Count() >= 3)
    {
        if(!partition) partition = &(*partitions)[partitions->AddToTail()];
        DecomposePolygon_Step(points, normal, holes, partition, original, &first);
        if(partition->m_Indices.Count() >= 3) partition = nullptr;
        else partition->m_Indices.RemoveAll();
    }
}
