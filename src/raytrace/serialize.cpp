#include "raytrace.h"

void RayTracingEnvironment::UnSerialize(CUtlBuffer &in)
{
    // Version and flags describe the stream, not the destination environment.
    const int version = in.GetInt();
    const int serializationFlags = in.GetInt();
    const int nodes = in.GetInt();
    const int triangles = in.GetInt();
    const int indices = in.GetInt();
    const int colors = in.GetInt();
    (void)version;
    (void)serializationFlags;
    for (int axis = 0; axis < 3; ++axis) m_MinBound[axis] = in.GetFloat();
    for (int axis = 0; axis < 3; ++axis) m_MaxBound[axis] = in.GetFloat();

    OptimizedKDTree.SetCount(nodes);
    for (int i = 0; i < nodes; ++i)
    {
        CacheOptimizedKDNode &node = OptimizedKDTree[i];
        node.Children = in.GetInt();
        if (node.NodeType() == KDNODE_STATE_LEAF)
            node.SetNumberOfTrianglesInLeafNode(in.GetInt());
        else
            node.SplittingPlaneValue = in.GetFloat();
    }
    OptimizedTriangleList.RemoveAll();
    OptimizedTriangleList.AddMultipleToTail(triangles);
    for (int i = 0; i < triangles; ++i)
    {
        TriIntersectData_t &triangle = OptimizedTriangleList[i].m_Data.m_IntersectData;
        triangle.m_flNx = in.GetFloat();
        triangle.m_flNy = in.GetFloat();
        triangle.m_flNz = in.GetFloat();
        triangle.m_flD = in.GetFloat();
        triangle.m_nTriangleID = static_cast<int32>(in.GetFloat());
        for (int edge = 0; edge < 6; ++edge) triangle.m_ProjectedEdgeEquations[edge] = in.GetFloat();
        triangle.m_nCoordSelect0 = in.GetUnsignedChar();
        triangle.m_nCoordSelect1 = in.GetUnsignedChar();
        triangle.m_nFlags = in.GetUnsignedChar();
        in.GetUnsignedChar(); // Reserved wire byte does not modify in-memory padding.
    }
    TriangleIndexList.SetCount(indices);
    for (int i = 0; i < indices; ++i) TriangleIndexList[i] = in.GetInt();
    TriangleColors.SetCount(colors);
    for (int i = 0; i < colors; ++i)
        for (int axis = 0; axis < 3; ++axis) TriangleColors[i][axis] = in.GetFloat();
}

void RayTracingEnvironment::Serialize(CUtlBuffer &out, uint32 serializationFlags) const
{
    out.PutInt(1); // Native format version.
    out.PutInt(serializationFlags);
    out.PutInt(OptimizedKDTree.Count());
    out.PutInt(OptimizedTriangleList.Count());
    out.PutInt(TriangleIndexList.Count());
    out.PutInt((serializationFlags & RT_ENV_SERIALIZE_COLORS) ? TriangleColors.Count() : 0);
    for (int axis = 0; axis < 3; ++axis) out.PutFloat(m_MinBound[axis]);
    for (int axis = 0; axis < 3; ++axis) out.PutFloat(m_MaxBound[axis]);

    for (int i = 0; i < OptimizedKDTree.Count(); ++i)
    {
        const CacheOptimizedKDNode &node = OptimizedKDTree[i];
        out.PutInt(node.Children);
        if (node.NodeType() == KDNODE_STATE_LEAF)
            out.PutInt(node.NumberOfTrianglesInLeaf());
        else
            out.PutFloat(node.SplittingPlaneValue);
    }
    for (int i = 0; i < OptimizedTriangleList.Count(); ++i)
    {
        const TriIntersectData_t &triangle = OptimizedTriangleList[i].m_Data.m_IntersectData;
        out.PutFloat(triangle.m_flNx);
        out.PutFloat(triangle.m_flNy);
        out.PutFloat(triangle.m_flNz);
        out.PutFloat(triangle.m_flD);
        // The native format stores the ID numerically as a float, not its bits.
        out.PutFloat(static_cast<float>(triangle.m_nTriangleID));
        for (int edge = 0; edge < 6; ++edge) out.PutFloat(triangle.m_ProjectedEdgeEquations[edge]);
        out.PutUnsignedChar(triangle.m_nCoordSelect0);
        out.PutUnsignedChar(triangle.m_nCoordSelect1);
        out.PutUnsignedChar(triangle.m_nFlags);
        out.PutUnsignedChar(0);
    }
    for (int i = 0; i < TriangleIndexList.Count(); ++i) out.PutInt(TriangleIndexList[i]);
    if (serializationFlags & RT_ENV_SERIALIZE_COLORS)
        for (int i = 0; i < TriangleColors.Count(); ++i)
            for (int axis = 0; axis < 3; ++axis) out.PutFloat(TriangleColors[i][axis]);
}
