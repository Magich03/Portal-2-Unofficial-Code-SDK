#include "mathlib/lightdesc.h"
#include <cstdio>
#include <cmath>
#include <cstring>

static unsigned state = 0x18253;
static float RandomPositive()
{
    state = state * 1664525u + 1013904223u;
    return float(state >> 16) / 65536.0f;
}

int main(int argc, char **argv)
{
    FILE *out = argc > 1 ? std::fopen(argv[1], "wb") : nullptr;
    if (argc > 1 && !out) return 1;
    for (int i = 0; i < 10000; ++i)
    {
        LightDesc_t light;
        std::memset(&light, 0, sizeof(light));
        light.m_Type = MATERIAL_LIGHT_SPOT;
        light.m_Color.Init(RandomPositive(), RandomPositive(), RandomPositive());
        light.m_Attenuation0 = RandomPositive();
        light.m_Attenuation1 = (i % 3) ? RandomPositive() : 0;
        light.m_Attenuation2 = (i % 5) ? RandomPositive() : 0;
        light.m_Theta = RandomPositive();
        light.m_Phi = light.m_Theta + RandomPositive();
        light.m_Range = RandomPositive() * 100;
        const float amount = 0.01f + RandomPositive() * 0.1f;
        light.RecalculateDerivedValues();
        float distance = light.DistanceAtWhichBrightnessIsLessThan(amount);
        if (!(distance >= 0.0f && std::isfinite(distance))) return 2;
        if (distance > 0)
        {
            const double attenuation = light.m_Attenuation0 + double(distance) *
                (light.m_Attenuation1 + double(distance) * light.m_Attenuation2);
            const double intensity = std::sqrt(double(light.m_Color.x)*light.m_Color.x +
                double(light.m_Color.y)*light.m_Color.y + double(light.m_Color.z)*light.m_Color.z);
            if (std::fabs(intensity / attenuation - amount) > 1e-5) return 3;
        }
        float values[] = {distance, light.m_ThetaDot, light.m_PhiDot,
            light.m_OneOverThetaDotMinusPhiDot, float(light.m_Flags)};
        if (out && std::fwrite(values, sizeof(values), 1, out) != 1) return 4;
    }
    LightDesc_t light;
    std::memset(&light, 0, sizeof(light));
    if (light.DistanceAtWhichBrightnessIsLessThan(0.1f) != 0) return 5;
    light.m_Color.Init(1, 0, 0);
    light.m_Attenuation0 = 100;
    if (light.DistanceAtWhichBrightnessIsLessThan(0.1f) != 0) return 6;
    light.m_Attenuation0 = 0;
    light.m_Attenuation1 = 2;
    if (std::fabs(light.DistanceAtWhichBrightnessIsLessThan(0.1f) - 5) > 1e-6f) return 7;
    light.m_ThetaDot = light.m_PhiDot = 0.5f;
    light.RecalculateOneOverThetaDotMinusPhiDot();
    if (light.m_OneOverThetaDotMinusPhiDot != 1) return 8;
    light.m_ThetaDot = 0.75f;
    light.RecalculateOneOverThetaDotMinusPhiDot();
    if (light.m_OneOverThetaDotMinusPhiDot != 4) return 9;
    light.m_ThetaDot = 0;
    light.RecalculateOneOverThetaDotMinusPhiDot();
    if (light.m_OneOverThetaDotMinusPhiDot != 1) return 10;
    Vector zero(0, 0, 0);
    if (VectorNormalize(zero) != 0 || zero.LengthSqr() != 0) return 12;
    Vector direction(3, -4, 0);
    if (VectorNormalize(direction) != 5 || std::fabs(direction.x - 0.6f) > 1e-6f ||
        std::fabs(direction.y + 0.8f) > 1e-6f || direction.z != 0) return 13;
    if (out && std::fclose(out)) return 11;
    std::puts("Light falloff: 10000 independent attenuation-equation checks and edge cases passed.");
    return 0;
}
