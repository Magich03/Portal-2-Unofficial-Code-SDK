#include "raytrace.h"

size_t RayTracingEnvironment::GetSerializationNumBytes(uint32 serializationFlags) const
{
    // The native wire format has a 48-byte header. Materials and lights are
    // not serialized; color records are optional and have their own count.
    size_t bytes = 48u + 8u * OptimizedKDTree.Count()
        + 48u * OptimizedTriangleList.Count() + 4u * TriangleIndexList.Count();
    if (serializationFlags & RT_ENV_SERIALIZE_COLORS)
        bytes += 12u * TriangleColors.Count();
    return bytes;
}
