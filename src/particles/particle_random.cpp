#include "particles/particles.h"

// Stable samples are indexed by collection seed and particle/operator sample ID.
float s_pRandomFloats[MAX_RANDOM_FLOATS] = {
#include "particle_random_values.inc"
};
