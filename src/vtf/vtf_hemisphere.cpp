#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>
#include "vtf_image_storage.h"
#include "mathlib/vector.h"

namespace
{
Vector OrientHemisphere(const Vector &n, LookDir_t direction)
{
    switch(direction)
    {
    case LOOK_DOWN_X: return Vector(n.z, n.y, -n.x);
    case LOOK_DOWN_NEGX: return Vector(-n.z, n.y, n.x);
    case LOOK_DOWN_Y: return Vector(-n.x, n.z, n.y);
    case LOOK_DOWN_NEGY: return Vector(n.x, -n.z, n.y);
    case LOOK_DOWN_NEGZ: return Vector(-n.x, n.y, -n.z);
    default: return n;
    }
}
const uint8 *HemisphereSample(CVTFImageStorage &image, int frame, LookDir_t direction,
    float x, float y)
{
    const float half = image.Width() * 0.5f;
    const float radiusSquared = half * half;
    const float distanceSquared = x * x + y * y;
    // Outside the disc the archive samples the horizon with the original x/y.
    const float z = std::sqrt((std::max)(0.0f, radiusSquared - distanceSquared));
    const float scale = 1.0f / half;
    const Vector n = OrientHemisphere(Vector(x * scale, y * scale, z * scale), direction);
    const float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
    int face;
    if(ax > ay && ax > az) face = n.x >= 0 ? 0 : 1;
    else if(ay >= ax && ay > az) face = n.y >= 0 ? 2 : 3;
    else face = n.z >= 0 ? 4 : 5;
    float u, v, projection;
    if(face < 2) { projection = half / n.x; u = -n.z; v = face == 1 ? n.y : -n.y; }
    else if(face < 4) { projection = half / n.y; u = face == 3 ? -n.x : n.x; v = n.z; }
    else { projection = half / n.z; u = face == 4 ? n.x : -n.x; v = -n.y; }
    // Retain the native half-texel subtraction and rounding sequence.
    const float px = ((u * projection + half) - 0.5f) + 0.5f;
    const float py = ((v * projection + half) - 0.5f) + 0.5f;
    const int sx = (std::max)(0, (std::min)(image.Width()-1, static_cast<int>(px)));
    const int sy = (std::max)(0, (std::min)(image.Height()-1, static_cast<int>(py)));
    return image.ImageData(frame, face, 0) + (sy * image.Width() + sx) * 4;
}
}

bool CVTFImageStorage::GenerateHemisphereMap(uint8 *output, int targetWidth,
    int targetHeight, LookDir_t lookDir, int frame)
{
    // The PC archive ignores target dimensions and writes Width()*Height().
    // Reject mismatches instead of overflowing a caller's smaller allocation.
    if(!output || !ImageData() || !IsCubeMap() || Format()!=IMAGE_FORMAT_RGBA8888 ||
        Depth()!=1 || targetWidth!=Width() || targetHeight!=Height() ||
        frame<0 || frame>=FrameCount() || lookDir<LOOK_DOWN_X || lookDir>LOOK_DOWN_NEGZ) return false;
    try
    {
        std::vector<uint8> result(static_cast<size_t>(ComputeMipSize(0)));
        for(int y=0;y<Height();++y)for(int x=0;x<Width();++x)
        {
            const float sx = x - Width()*0.5f, sy = Height()*0.5f - y;
            const uint8 *samples[4] = {
                HemisphereSample(*this,frame,lookDir,sx,sy),
                HemisphereSample(*this,frame,lookDir,sx+0.25f,sy),
                HemisphereSample(*this,frame,lookDir,sx+0.25f,sy+0.25f),
                HemisphereSample(*this,frame,lookDir,sx,sy+0.25f)};
            for(int channel=0;channel<4;++channel)
                result[(y*Width()+x)*4+channel] = static_cast<uint8>((samples[0][channel]+
                    samples[1][channel]+samples[2][channel]+samples[3][channel])/4);
        }
        std::memcpy(output,result.data(),result.size());
        return true;
    }
    catch(const std::bad_alloc &) { return false; }
}
