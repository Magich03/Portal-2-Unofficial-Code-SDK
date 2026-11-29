#include "particles/particles.h"
#include <cstring>

void CParticleAttributeAddressTable::CopyParticleAttributes(int source, int destination) const
{
    if (source < 0 || destination < 0 || source == destination) return;
    for (int attribute = 0; attribute < MAX_PARTICLE_ATTRIBUTES; ++attribute)
    {
        const size_t stride = m_nFloatStrides[attribute];
        if (!m_pAttributes[attribute]) continue;
        if (stride == 4)
        {
            // Scalar floats and integer attributes share this storage. Copy
            // bits so integer values never undergo floating-point conversion.
            std::memcpy(m_pAttributes[attribute] + destination,
                m_pAttributes[attribute] + source, sizeof(float));
        }
        else if (stride == 12)
        {
            const size_t sourceOffset = size_t(source / 4) * 12 + (source & 3);
            const size_t destinationOffset = size_t(destination / 4) * 12 + (destination & 3);
            for (size_t component = 0; component < 3; ++component)
                std::memcpy(m_pAttributes[attribute] + destinationOffset + component * 4,
                    m_pAttributes[attribute] + sourceOffset + component * 4, sizeof(float));
        }
        // Zero strides are constant attributes; other layouts are not mutable
        // scalar/FourVectors particle attributes and are left untouched.
    }
}
