#include "vtf_file.h"
#include "tier1/utlbuffer.h"
#include <algorithm>
#include <climits>
#include <cstring>
#include <new>

namespace
{
void Put16(std::vector<uint8> &bytes, size_t at, unsigned value)
{
    bytes[at] = static_cast<uint8>(value); bytes[at+1] = static_cast<uint8>(value >> 8);
}
void Put32(std::vector<uint8> &bytes, size_t at, uint32 value)
{
    for (int i = 0; i < 4; ++i) bytes[at+i] = static_cast<uint8>(value >> (8*i));
}
void PutFloat(std::vector<uint8> &bytes, size_t at, float value)
{
    uint32 bits; memcpy(&bits, &value, 4); Put32(bytes, at, bits);
}
struct Resource { uint32 type; const void *data; size_t size; };
}

bool WriteVTFFile(CUtlBuffer &output, CVTFImageStorage &image, const CVTFResources &resources,
    const VTFFileMetadata &metadata, const void *lowResData, size_t lowResSize)
{
    if (!output.IsValid() || output.TellPut() < 0 || !image.ImageData() || image.ComputeTotalSize() <= 0 ||
        image.Width() > 65535 || image.Height() > 65535 || image.Depth() > 65535 || image.FrameCount() > 65535) return false;
    int expectedLowRes = 0;
    if (metadata.lowResWidth && metadata.lowResHeight)
    {
        if (metadata.lowResFormat < 0 || metadata.lowResFormat >= NUM_IMAGE_FORMATS) return false;
        expectedLowRes = ImageLoader::GetMemRequired(metadata.lowResWidth, metadata.lowResHeight, 1, metadata.lowResFormat, false);
    }
    if (expectedLowRes < 0 || lowResSize != static_cast<size_t>(expectedLowRes) || (lowResSize && !lowResData)) return false;
    const unsigned count = resources.GetResourceTypes(nullptr, 0);
    if (count + 1 + (lowResSize != 0) > MAX_RSRC_DICTIONARY_ENTRIES) return false;
    try
    {
        std::vector<uint32> types(count);
        resources.GetResourceTypes(types.data(), static_cast<int>(types.size()));
        std::vector<Resource> entries;
        if (lowResSize) entries.push_back({VTF_LEGACY_RSRC_LOW_RES_IMAGE, lowResData, lowResSize});
        entries.push_back({VTF_LEGACY_RSRC_IMAGE, nullptr, static_cast<size_t>(image.ComputeTotalSize())});
        unsigned long long total = 80 + 8 * (count + entries.size()) + lowResSize + image.ComputeTotalSize();
        for (uint32 type : types)
        {
            if (type == VTF_LEGACY_RSRC_IMAGE || type == VTF_LEGACY_RSRC_LOW_RES_IMAGE) return false;
            size_t size = 0; const void *data = resources.GetResourceData(type, &size);
            if (!data || !size || size > INT_MAX) return false;
            entries.push_back({type, data, size});
            if (size != 4) total += 4 + size;
        }
        if (total > static_cast<unsigned>(INT_MAX - output.TellPut())) return false;
        std::sort(entries.begin(), entries.end(), [](const Resource &a, const Resource &b) { return a.type < b.type; });
        const size_t headerSize = 80 + entries.size() * 8;
        std::vector<uint8> bytes(static_cast<size_t>(total), 0);
        memcpy(bytes.data(), "VTF", 3);
        Put32(bytes, 4, 7); Put32(bytes, 8, 5); Put32(bytes, 12, static_cast<uint32>(headerSize));
        Put16(bytes, 16, image.Width()); Put16(bytes, 18, image.Height()); Put32(bytes, 20, image.Flags());
        Put16(bytes, 24, image.FrameCount()); Put16(bytes, 26, metadata.startFrame);
        for (int i = 0; i < 3; ++i) PutFloat(bytes, 32 + i * 4, metadata.reflectivity[i]);
        PutFloat(bytes, 48, metadata.bumpScale); Put32(bytes, 52, image.Format()); bytes[56] = static_cast<uint8>(image.MipCount());
        Put32(bytes, 57, metadata.lowResFormat); bytes[61] = metadata.lowResWidth; bytes[62] = metadata.lowResHeight;
        Put16(bytes, 63, image.Depth()); Put32(bytes, 68, static_cast<uint32>(entries.size()));
        size_t cursor = headerSize;
        if (lowResSize) { memcpy(bytes.data() + cursor, lowResData, lowResSize); cursor += lowResSize; }
        size_t imageEntry = 0;
        for (size_t i = 0; i < entries.size(); ++i)
        {
            const auto &entry = entries[i]; const size_t at = 80 + i * 8;
            Put32(bytes, at, entry.type);
            if (entry.type == VTF_LEGACY_RSRC_LOW_RES_IMAGE)
                Put32(bytes, at+4, static_cast<uint32>(output.TellPut() + headerSize));
            else if (entry.type == VTF_LEGACY_RSRC_IMAGE) imageEntry = at;
            else if (entry.size == 4)
            {
                Put32(bytes, at, entry.type | RSRCF_HAS_NO_DATA_CHUNK);
                memcpy(bytes.data() + at+4, entry.data, 4);
            }
            else
            {
                Put32(bytes, at+4, static_cast<uint32>(output.TellPut() + cursor));
                Put32(bytes, cursor, static_cast<uint32>(entry.size)); cursor += 4;
                memcpy(bytes.data() + cursor, entry.data, entry.size); cursor += entry.size;
            }
        }
        Put32(bytes, imageEntry+4, static_cast<uint32>(output.TellPut() + cursor));
        for (int mip = image.MipCount()-1; mip >= 0; --mip)
            for (int frame = 0; frame < image.FrameCount(); ++frame)
                for (int face = 0; face < image.FaceCount(); ++face)
                {
                    const int size = image.ComputeMipSize(mip);
                    memcpy(bytes.data() + cursor, image.ImageData(frame, face, mip), size); cursor += size;
                }
        if (cursor != bytes.size()) return false;
        output.Put(bytes.data(), static_cast<int>(bytes.size()));
        return output.IsValid();
    }
    catch (const std::bad_alloc &) { return false; }
}
