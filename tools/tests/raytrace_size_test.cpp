#include "raytrace.h"
#include <cstdio>
#include <cstdlib>

static void check(bool ok) { if (!ok) std::exit(2); }
int main(int argc, char **argv)
{
    if (argc != 2) return 1;
    FILE *out = std::fopen(argv[1], "wb");
    if (!out) return 1;
    const unsigned flags[] = {0, 1, 2, 3, 0x80000000u, 0x80000001u, 0xfffffffeu, 0xffffffffu};
    for (int test = 0; test < 1000; ++test)
    {
        RayTracingEnvironment scene;
        const int triangles = test == 0 ? 0 : (test * 37) % 3073;
        const int nodes = (test * 13) % 401;
        const int indices = (test * 23) % 5021;
        const int colors = (test * 29) % 3011;
        scene.OptimizedTriangleList.AddMultipleToTail(triangles);
        scene.OptimizedKDTree.SetCount(nodes);
        scene.TriangleIndexList.SetCount(indices);
        scene.TriangleColors.SetCount(colors);
        scene.TriangleMaterials.SetCount(test % 31);
        scene.LightList.SetCount(test % 11);
        scene.Flags = test % 8;
        for (unsigned flag : flags)
        {
            const size_t size = scene.GetSerializationNumBytes(flag);
            check(size == 48u + nodes * 8u + triangles * 48u + indices * 4u + ((flag & 1) ? colors * 12u : 0u));
            // Float output matches the shared comparator's format; these sizes
            // remain small enough to be represented exactly.
            const float value = float(size);
            check(std::fwrite(&value, sizeof(value), 1, out) == 1);
        }
    }
    check(std::fclose(out) == 0);
    std::puts("8000 serialization sizes: counts, block boundaries, flags and ignored arrays passed");
}
