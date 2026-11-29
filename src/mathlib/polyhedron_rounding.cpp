#include <cmath>

// The out-of-line Portal 2 entry point evaluates the scale and bias in extended
// precision before floor. Double preserves every relevant finite float bit at
// the half-grid boundary; a float intermediate would round ties prematurely.
float PolyhedronFloatStandardize(float value)
{
    return static_cast<float>(std::floor(static_cast<double>(value) * 524288.0 + 0.5) / 524288.0);
}
