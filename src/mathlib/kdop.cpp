#include "mathlib/ssemath.h"

// Reference directions: evidence/kdop-directions-provenance.json.
const fltx4 g_KDop32XDirs[4] = {
    {1.0f, 0.0f, 0.0f, -0.577977002f},
    {0.576708019f, -0.579777002f, -0.573256016f, -0.804198027f},
    {-0.802748978f, 0.806846976f, 0.592951f, -0.00541500002f},
    {0.000459000003f, 0.444936007f, -0.195083007f, 0.439081997f}
};

const fltx4 g_KDop32YDirs[4] = {
    {0.0f, 1.0f, 0.0f, -0.57753402f},
    {-0.578924f, -0.575788975f, 0.578999996f, 0.000770999992f},
    {0.596314013f, 0.590759993f, -0.001819f, -0.806918979f},
    {-0.597894013f, 0.873484015f, -0.443078011f, 0.202337995f}
};

const fltx4 g_KDop32ZDirs[4] = {
    {0.0f, 0.0f, 1.0f, 0.576538026f},
    {0.576416016f, -0.576476991f, 0.579773009f, 0.594359994f},
    {0.00158699998f, -0.000670999987f, 0.805236995f, -0.590637028f},
    {0.801575005f, 0.197632f, -0.875f, -0.875365973f}
};

void KDop32_t::AddPointSet(const Vector *points, int count)
{
    for (int point = 0; point < count; ++point)
    {
        const fltx4 x = ReplicateX4(points[point].x);
        const fltx4 y = ReplicateX4(points[point].y);
        const fltx4 z = ReplicateX4(points[point].z);
        for (int group = 0; group < 4; ++group)
        {
            const fltx4 xy = AddSIMD(MulSIMD(g_KDop32YDirs[group], y),
                                    MulSIMD(g_KDop32XDirs[group], x));
            const fltx4 projection = AddSIMD(xy, MulSIMD(g_KDop32ZDirs[group], z));
            m_Mins[group] = MinSIMD(projection, m_Mins[group]);
            m_Maxes[group] = MaxSIMD(projection, m_Maxes[group]);
        }
    }
}

void KDop32_t::CreateFromPointSet(const Vector *points, int count)
{
    Init();
    AddPointSet(points, count);
}
