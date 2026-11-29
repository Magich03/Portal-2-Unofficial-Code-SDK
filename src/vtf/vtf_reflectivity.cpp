#include "vtf_image_storage.h"
#include "mathlib/mathlib.h"

bool CVTFImageStorage::ComputeReflectivity(Vector &result)
{
    if (m_format != IMAGE_FORMAT_RGBA8888)
    {
        result.Init(0.2f, 0.2f, 0.2f);
        return true;
    }
    if (!ImageData() || !m_frames || !m_faces) return false;
    const int pixels = ComputeMipSize(0) / 4;
    if (!pixels) return false;
    const float inversePixels = 1.0f / pixels;
    Vector total(0.0f, 0.0f, 0.0f);
    for (int frame=0; frame<m_frames; ++frame) for (int face=0; face<m_faces; ++face)
    {
        const uint8 *source = ImageData(frame, face, 0);
        Vector sum(0.0f, 0.0f, 0.0f);
        for (int pixel=0; pixel<pixels; ++pixel, source+=4)
        {
            sum.x += TextureToLinear(source[0]);
            sum.y += TextureToLinear(source[1]);
            sum.z += TextureToLinear(source[2]);
        }
        total.x += sum.x * inversePixels;
        total.y += sum.y * inversePixels;
        total.z += sum.z * inversePixels;
    }
    const float inverseImages = 1.0f / (m_frames * m_faces);
    result.Init(total.x * inverseImages, total.y * inverseImages, total.z * inverseImages);
    return true;
}
