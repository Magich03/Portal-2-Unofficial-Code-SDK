#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

void FastSinCos(float x, float *s, float *c);
float FastCos(float x);

int main(int argc, char **argv)
{
    FILE *out = argc > 1 ? std::fopen(argv[1], "wb") : nullptr;
    if (argc > 1 && !out) return 1;
    std::uint32_t state = 0x124908;
    double maxError = 0;
    const float special[] = {0.0f, -0.0f, 1.5707963267948966f,
        -1.5707963267948966f, 3.141592653589793f, -3.141592653589793f,
        std::numeric_limits<float>::min(), -std::numeric_limits<float>::min(),
        std::numeric_limits<float>::denorm_min(), -std::numeric_limits<float>::denorm_min(),
        std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(),
        std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN()};
    const int specialCount = sizeof(special) / sizeof(special[0]);
    for (int i = 0; i < 100000 + specialCount; ++i)
    {
        state = state * 1664525u + 1013904223u;
        float x;
        if (i < specialCount) x = special[i];
        else if (i < 50000 + specialCount) x = (float(int(state >> 8)) / 16777216.0f - 0.5f) * 2000.0f;
        else std::memcpy(&x, &state, sizeof(x));
        float s, c;
        FastSinCos(x, &s, &c);
        const float values[] = {x, s, c, FastCos(x)};
        if (out && std::fwrite(values, sizeof(values), 1, out) != 1) return 2;
        if (std::isfinite(x) && std::fabs(x) <= 1000.0f)
        {
            const double errors[] = {std::fabs(s - std::sin(double(x))),
                std::fabs(c - std::cos(double(x))), std::fabs(values[3] - std::cos(double(x)))};
            for (double error : errors)
            {
                if (error > maxError) maxError = error;
                if (!(error < 0.0003)) return 3;
            }
        }
    }
    if (out && std::fclose(out)) return 4;
    std::printf("Fast trig: 100015 inputs; maximum absolute error for |x| <= 1000: %.9g\n", maxError);
    return 0;
}
