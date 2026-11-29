#pragma once
#include "mathlib/polygon.h"

bool IsPointInPolygon(const CUtlVector<Vector> &,const SubPolygon_t &,const Vector &,const Vector &);
bool PointsInsideConvexArea(const CUtlVector<Vector> &,const SubPolygon_t &,const Vector &,int,int,const SubPolygon_t &);
bool LineSegmentIntersectsPolygon(const CUtlVector<Vector> &,const Vector &,const Vector &,
    const Vector &,const SubPolygon_t &,float *,Vector *,Vector *,int *);
void FindLineSegmentIntersectingDiagonal(const CUtlVector<Vector> &,const Vector &,
    const CUtlVector<SubPolygon_t> &,const Vector &,const Vector &,Vector *,Vector *,int *,int *);
