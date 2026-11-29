#include "vtf_file.h"
#include <climits>

namespace
{
const VTFFileResourceInfo *FindStock(const VTFFileHeaderInfo &info, uint32 type)
{
    for (const auto &entry : info.resources)
        if (entry.tag == type) return &entry;
    return nullptr;
}
void Store(int *offset, int *size, int position = 0, int bytes = 0)
{
    if (offset) *offset = position;
    if (size) *size = bytes;
}
}

void VTFLowResFileInfo(const VTFFileHeaderInfo &info, int *offset, int *size)
{
    const auto *entry = FindStock(info, VTF_LEGACY_RSRC_LOW_RES_IMAGE);
    if (!entry || entry->value > INT_MAX || info.lowResBytes < 0) { Store(offset, size); return; }
    Store(offset, size, static_cast<int>(entry->value), info.lowResBytes);
}

bool VTFImageFileInfo(const CVTFImageStorage &image, const VTFFileHeaderInfo &info,
    int frame, int face, int mip, int *offset, int *size)
{
    Store(offset, size);
    const auto *entry = FindStock(info, VTF_LEGACY_RSRC_IMAGE);
    // VTF 7.0's historical sphere-map face query aliases the last cube face.
    if (image.IsCubeMap() && info.minorVersion == 0 && face == 6) face = 5;
    if (!entry || frame < 0 || frame >= image.FrameCount() || face < 0 || face >= image.FaceCount() ||
        mip < 0 || mip >= image.MipCount()) return false;
    const unsigned long long mipBytes = image.ComputeMipSize(mip);
    unsigned long long position = entry->value;
    for (int level = image.MipCount()-1; level > mip; --level)
        position += static_cast<unsigned long long>(image.ComputeMipSize(level)) * image.FaceCount() * image.FrameCount();
    position += (static_cast<unsigned long long>(frame) * image.FaceCount() + face) * mipBytes;
    if (position > INT_MAX || mipBytes > INT_MAX || position + mipBytes > INT_MAX) return false;
    Store(offset, size, static_cast<int>(position), static_cast<int>(mipBytes));
    return true;
}

int VTFFileSize(const CVTFImageStorage &image, const VTFFileHeaderInfo &info, int skipMips)
{
    const auto *entry = FindStock(info, VTF_LEGACY_RSRC_IMAGE);
    if (!entry || skipMips < 0 || skipMips > image.MipCount()) return 0;
    const unsigned long long bytes = entry->value + static_cast<unsigned long long>(image.ComputeFaceSize(skipMips)) *
        image.FaceCount() * image.FrameCount();
    return bytes <= INT_MAX ? static_cast<int>(bytes) : 0;
}
