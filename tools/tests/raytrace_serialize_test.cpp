#include "raytrace.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
static void check(bool ok) { if (!ok) std::exit(2); }
int main(int argc, char **argv)
{
    if (argc != 2) return 1;
    MathLib_Init();
    FILE *file = std::fopen(argv[1], "wb"); if (!file) return 1;
    for (int test = 0; test < 20; ++test)
    for (int big = 0; big < 2; ++big)
    for (unsigned colors = 0; colors < 2; ++colors)
    {
        RayTracingEnvironment scene;
        scene.m_MinBound.Init(-1, -2, -3); scene.m_MaxBound.Init(4, 5, 6);
        scene.OptimizedKDTree.SetCount(5);
        scene.OptimizedTriangleList.AddMultipleToTail(17);
        scene.TriangleIndexList.SetCount(23);
        scene.TriangleColors.SetCount(17);
        std::vector<unsigned char> expected;
        auto integer = [&](unsigned value) { for (int n=0;n<4;++n) expected.push_back(static_cast<unsigned char>(value >> (8*(big?3-n:n)))); };
        auto floating = [&](float value) { unsigned bits; std::memcpy(&bits,&value,4); integer(bits); };
        const unsigned flags = colors | (test % 2 ? 0x80000000u : 0u);
        integer(1); integer(flags); integer(5); integer(17); integer(23); integer(colors?17:0);
        for(int n=0;n<3;++n) floating(scene.m_MinBound[n]);
        for(int n=0;n<3;++n) floating(scene.m_MaxBound[n]);
        for(int n=0;n<5;++n)
        {
            auto &node=scene.OptimizedKDTree[n]; node.Children=(n<<2)|(n%4);
            integer(node.Children);
            if(node.NodeType()==KDNODE_STATE_LEAF) {node.SetNumberOfTrianglesInLeafNode(11); integer(11);}
            else {node.SplittingPlaneValue=(n-test)*0.25f; floating(node.SplittingPlaneValue);}
        }
        for(int n=0;n<17;++n)
        {
            auto &t=scene.OptimizedTriangleList[n].m_Data.m_IntersectData;
            t.m_flNx=0.25f*n; t.m_flNy=-0.5f; t.m_flNz=1; t.m_flD=float(test);
            t.m_nTriangleID=(n%2 ? -1:1)*(16777217+n+test);
            floating(t.m_flNx); floating(t.m_flNy); floating(t.m_flNz); floating(t.m_flD); floating(float(t.m_nTriangleID));
            for(int e=0;e<6;++e) {t.m_ProjectedEdgeEquations[e]=(n-e)*0.125f; floating(t.m_ProjectedEdgeEquations[e]);}
            t.m_nCoordSelect0=n%3; t.m_nCoordSelect1=(n+1)%3; t.m_nFlags=n%4; t.m_unused0=123;
            expected.push_back(t.m_nCoordSelect0); expected.push_back(t.m_nCoordSelect1); expected.push_back(t.m_nFlags); expected.push_back(0);
            scene.TriangleColors[n].Init(n*0.125f,0.5f,0.75f);
        }
        for(int n=0;n<23;++n) {scene.TriangleIndexList[n]=n%17; integer(n%17);}
        if(colors) for(int n=0;n<17;++n) for(int axis=0;axis<3;++axis) floating(scene.TriangleColors[n][axis]);
        CUtlBuffer buffer; buffer.SetBigEndian(big!=0);
        scene.Serialize(buffer,flags);
        check(buffer.IsValid()); check(buffer.TellPut()==expected.size());
        check(scene.GetSerializationNumBytes(flags)==expected.size());
        check(std::memcmp(buffer.Base(),expected.data(),expected.size())==0);
        // Decode an independently encoded stream, into an already populated
        // environment. Unserialized fields must retain their previous values.
        RayTracingEnvironment restored;
        restored.Flags = 7;
        restored.TriangleMaterials.AddToTail(123);
        restored.LightList.SetCount(1);
        restored.OptimizedKDTree.SetCount(9);
        restored.OptimizedTriangleList.AddMultipleToTail(32);
        restored.TriangleIndexList.SetCount(31);
        restored.TriangleColors.SetCount(25);
        for(int n=0;n<32;++n) restored.OptimizedTriangleList[n].m_Data.m_IntersectData.m_unused0=77;
        CUtlBuffer input(expected.data(),int(expected.size()),CUtlBuffer::READ_ONLY);
        input.SetBigEndian(big!=0);
        restored.UnSerialize(input);
        check(input.IsValid() && input.TellGet()==expected.size());
        check(restored.Flags==7 && restored.TriangleMaterials.Count()==1 && restored.TriangleMaterials[0]==123 && restored.LightList.Count()==1);
        check(restored.OptimizedKDTree.Count()==5 && restored.OptimizedTriangleList.Count()==17 && restored.TriangleIndexList.Count()==23);
        check(restored.TriangleColors.Count()==(colors?17:0));
        for(int n=0;n<17;++n)
        {
            const auto &original=scene.OptimizedTriangleList[n].m_Data.m_IntersectData;
            const auto &decoded=restored.OptimizedTriangleList[n].m_Data.m_IntersectData;
            check(decoded.m_nTriangleID==int(float(original.m_nTriangleID)));
            check(decoded.m_unused0==77);
        }
        CUtlBuffer again; again.SetBigEndian(big!=0);
        restored.Serialize(again,flags);
        check(again.TellPut()==expected.size() && std::memcmp(again.Base(),expected.data(),expected.size())==0);
        for(unsigned char byte : expected) {float value=byte;check(std::fwrite(&value,4,1,file)==1);}
    }
    for(int big=0;big<2;++big)
    {
        RayTracingEnvironment scene;
        scene.AddQuad(42,Vector(-10,-10,0),Vector(10,-10,0),Vector(10,10,0),Vector(-10,10,0),Vector(1,0,0));
        scene.SetupAccelerationStructure();
        CUtlBuffer bytes; bytes.SetBigEndian(big!=0); scene.Serialize(bytes,RT_ENV_SERIALIZE_COLORS);
        RayTracingEnvironment restored; restored.UnSerialize(bytes);
        check(bytes.IsValid());
        for(int i=0;i<100;++i)
        {
            FourRays rays;
            for(int lane=0;lane<4;++lane)
            {
                rays.origin.X(lane)=(i%20)-9.25f;
                rays.origin.Y(lane)=lane*8.0f-9.5f;
                rays.origin.Z(lane)=10;
                rays.direction.X(lane)=0; rays.direction.Y(lane)=0; rays.direction.Z(lane)=-1;
            }
            RayTracingResult original,decoded;
            scene.Trace4Rays(rays,Four_Zeros,ReplicateX4(100),&original);
            restored.Trace4Rays(rays,Four_Zeros,ReplicateX4(100),&decoded);
            for(int lane=0;lane<4;++lane)
            {
                check(original.HitIds[lane]==decoded.HitIds[lane]);
                check(SubFloat(original.HitDistance,lane)==SubFloat(decoded.HitDistance,lane));
                check((decoded.HitIds[lane]>=0)==(lane<3));
                if(lane<3) check(SubFloat(decoded.HitDistance,lane)==10);
            }
        }
    }
    check(std::fclose(file)==0);
    std::puts("80 native wire-format cases and 800 restored-scene rays passed");
}
