#include "vtf_file.h"
#include "tier1/utlbuffer.h"
#include <climits>
#include <cstring>
#include <new>
#include <utility>

namespace
{
unsigned Read16(const uint8 *p) { return p[0] | (unsigned(p[1]) << 8); }
uint32 Read32(const uint8 *p)
{
    return uint32(p[0]) | (uint32(p[1]) << 8) | (uint32(p[2]) << 16) | (uint32(p[3]) << 24);
}
float ReadFloat(const uint8 *p)
{
    uint32 bits = Read32(p); float value; memcpy(&value, &bits, 4); return value;
}
struct ResourceSpan { uint32 type; const uint8 *data; size_t size; };
}

bool ReadVTFFileHeader(CUtlBuffer &input, CVTFImageStorage &image,
    VTFFileMetadata &metadata, VTFFileHeaderInfo &fileInfo)
{
    const int start = input.TellGet(), end = input.TellMaxPut();
    if (!input.IsValid() || start < 0 || end < start || end - start < 64) return false;
    const auto *base = static_cast<const uint8 *>(input.Base());
    const uint8 *header = base + start;
    if (memcmp(header, "VTF\0", 4) || Read32(header+4) != 7 || Read32(header+8) > 5) return false;
    const uint32 minor = Read32(header+8);
    const uint32 baseHeaderSize = minor < 2 ? 64 : 80;
    if (unsigned(end-start) < baseHeaderSize) return false;
    const uint32 headerSize = Read32(header+12), count = minor >= 3 ? Read32(header+68) : 0;
    if (count > MAX_RSRC_DICTIONARY_ENTRIES || headerSize < baseHeaderSize + count * 8 || headerSize > unsigned(end-start)) return false;
    const int width = Read16(header+16), height = Read16(header+18), depth = minor < 2 ? 1 : Read16(header+63);
    const int frames = Read16(header+24), mips = header[56];
    const uint32 flags = Read32(header+20) & (minor <= 3 ? 0x2e87fbffu : 0xffffffffu);
    const uint32 rawFormat = Read32(header+52);
    if (!width || !height || !depth || !frames || !mips || mips > 31 || rawFormat >= NUM_IMAGE_FORMATS) return false;
    VTFFileMetadata parsed;
    parsed.startFrame = static_cast<unsigned short>(Read16(header+26));
    for (int i=0; i<3; ++i) parsed.reflectivity[i] = ReadFloat(header+32+i*4);
    parsed.bumpScale = ReadFloat(header+48);
    parsed.lowResFormat = static_cast<ImageFormat>(Read32(header+57));
    parsed.lowResWidth = header[61]; parsed.lowResHeight = header[62];
    if (!parsed.lowResWidth || !parsed.lowResHeight) parsed.lowResWidth = parsed.lowResHeight = 0;
    int thumbnailBytes = 0;
    if (parsed.lowResWidth && parsed.lowResHeight)
    {
        if (parsed.lowResFormat < 0 || parsed.lowResFormat >= NUM_IMAGE_FORMATS) return false;
        thumbnailBytes = ImageLoader::GetMemRequired(parsed.lowResWidth, parsed.lowResHeight, 1, parsed.lowResFormat, false);
        if (thumbnailBytes < 0) return false;
    }
    try
    {
        CVTFImageStorage layout;
        if (!layout.Init(width, height, depth, static_cast<ImageFormat>(rawFormat), flags, frames, -1, false) ||
            mips > layout.MipCount() || layout.ComputeTotalSize() <= 0) return false;
        VTFFileHeaderInfo info;
        info.minorVersion = minor; info.headerSize = headerSize;
        info.headerEnd = static_cast<uint32>(start) + baseHeaderSize + count * 8;
        info.storedMipCount = mips; info.lowResBytes = thumbnailBytes;
        uint32 previousType = 0;
        for (uint32 i=0; i<count; ++i)
        {
            const uint8 *entry = header+baseHeaderSize+i*8;
            VTFFileResourceInfo resource;
            resource.tag = Read32(entry); resource.value = Read32(entry+4);
            memcpy(resource.inlineData, entry+4, 4);
            const uint32 type = resource.tag & ~RSRCF_MASK;
            if (i && type <= previousType) return false;
            previousType = type;
            info.resources.push_back(resource);
        }
        if (!count)
        {
            if (thumbnailBytes) info.resources.push_back({VTF_LEGACY_RSRC_LOW_RES_IMAGE, info.headerEnd});
            info.resources.push_back({VTF_LEGACY_RSRC_IMAGE, info.headerEnd + static_cast<uint32>(thumbnailBytes)});
        }
        image = std::move(layout); metadata = parsed; fileInfo = std::move(info);
        input.SeekGet(CUtlBuffer::SEEK_HEAD, static_cast<int>(fileInfo.headerEnd));
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}

bool ReadVTFFile(CUtlBuffer &input, CVTFImageStorage &image, CVTFResources &resources,
    VTFFileMetadata &metadata, std::vector<uint8> &lowResData, int skipMipLevels)
{
    const int start = input.TellGet(), end = input.TellMaxPut();
    if (!input.IsValid() || start < 0 || end < start) return false;
    const auto *base = static_cast<const uint8 *>(input.Base());
    CUtlBuffer headerInput(base, end, CUtlBuffer::READ_ONLY);
    headerInput.SeekGet(CUtlBuffer::SEEK_HEAD, start);
    CVTFImageStorage headerLayout;
    VTFFileMetadata parsed;
    VTFFileHeaderInfo fileInfo;
    if (!ReadVTFFileHeader(headerInput, headerLayout, parsed, fileInfo)) return false;
    const uint32 minor = fileInfo.minorVersion, headerSize = fileInfo.headerSize;
    const int width = headerLayout.Width(), height = headerLayout.Height(), depth = headerLayout.Depth();
    const int frames = headerLayout.FrameCount(), mips = fileInfo.storedMipCount;
    const uint32 flags = headerLayout.Flags(), rawFormat = headerLayout.Format();
    const int thumbnailBytes = fileInfo.lowResBytes;
    if (skipMipLevels < 0) skipMipLevels = 0;
    if (skipMipLevels > mips) return false;
    try
    {
        CVTFImageStorage loaded;
        if (!loaded.Init(width, height, depth, static_cast<ImageFormat>(rawFormat), flags, frames, mips, false) ||
            loaded.MipCount() != mips || loaded.ComputeTotalSize() <= 0) return false;
        const size_t retainedBytes = static_cast<size_t>(loaded.ComputeFaceSize(skipMipLevels)) * loaded.FaceCount() * frames;
        int outputWidth, outputHeight, outputDepth;
        loaded.ComputeMipLevelDimensions(skipMipLevels, &outputWidth, &outputHeight, &outputDepth);
        CVTFImageStorage outputLayout;
        if (!outputLayout.Init(width, height, depth, static_cast<ImageFormat>(rawFormat), flags, frames, -1, false) ||
            skipMipLevels >= outputLayout.MipCount() || mips > outputLayout.MipCount()) return false;
        auto bounded = [&](uint32 offset, size_t size) {
            return offset >= static_cast<unsigned>(start) + headerSize && offset <= static_cast<unsigned>(end) && size <= static_cast<unsigned>(end) - offset;
        };
        uint32 imageOffset = 0, thumbnailOffset = 0;
        std::vector<ResourceSpan> spans;
        for (const auto &entry : fileInfo.resources)
        {
            const uint32 tag = entry.tag, type = tag & ~RSRCF_MASK, value = entry.value;
            if (type == VTF_LEGACY_RSRC_IMAGE || type == VTF_LEGACY_RSRC_LOW_RES_IMAGE)
            {
                if (tag != type) return false;
                const size_t size = type == VTF_LEGACY_RSRC_IMAGE ? retainedBytes : thumbnailBytes;
                if (!bounded(value, size)) return false;
                if (type == VTF_LEGACY_RSRC_IMAGE) imageOffset = value;
                else thumbnailOffset = value;
            }
            else if (tag & RSRCF_HAS_NO_DATA_CHUNK) spans.push_back({type, entry.inlineData, 4});
            else
            {
                if (!bounded(value, 4)) return false;
                const uint32 size = Read32(base+value);
                if (!size || size > INT_MAX || !bounded(value, size_t(4)+size)) return false;
                spans.push_back({type, base+value+4, size});
            }
        }
        if (!imageOffset || (thumbnailBytes && !thumbnailOffset)) return false;
        // Older cubemaps can carry a seventh, obsolete sphere-map face per
        // frame and mip. The archive loader also accepts stale six-face files
        // when the seventh-face layout does not fit the supplied buffer.
        bool skipSphere = loaded.IsCubeMap() && minor >= 1 && minor < 5;
        const size_t sixFaceBytes = retainedBytes;
        const size_t sevenFaceBytes = sixFaceBytes + sixFaceBytes / 6;
        // An exact full six-face payload identifies stale cubemaps even when
        // a shorter seven-face prefix would also fit during skipped-mip loads.
        // The historical loader misses this case and consumes wrong offsets.
        if (skipSphere && (static_cast<size_t>(end)-imageOffset == static_cast<size_t>(loaded.ComputeTotalSize()) ||
            !bounded(imageOffset, sevenFaceBytes))) skipSphere = false;
        const size_t diskBytes = skipSphere ? sevenFaceBytes : sixFaceBytes;
        if (!bounded(imageOffset, diskBytes)) return false;
        // Allocation starts only after all image, thumbnail and resource spans
        // have been checked against the supplied buffer.
        if (!loaded.Init(outputWidth, outputHeight, outputDepth, static_cast<ImageFormat>(rawFormat), flags, frames)) return false;
        CVTFResources loadedResources;
        for (const auto &span : spans)
            if (!loadedResources.SetResourceData(span.type, span.data, span.size)) return false;
        std::vector<uint8> thumbnail;
        if (thumbnailBytes) thumbnail.assign(base+thumbnailOffset, base+thumbnailOffset+thumbnailBytes);
        size_t cursor = imageOffset;
        for (int mip=mips-skipMipLevels-1; mip>=0; --mip)
            for (int frame=0; frame<frames; ++frame)
            {
                for (int face=0; face<loaded.FaceCount(); ++face)
                {
                    const int bytes = loaded.ComputeMipSize(mip);
                    memcpy(loaded.ImageData(frame, face, mip), base+cursor, bytes); cursor += bytes;
                }
                if (skipSphere) cursor += loaded.ComputeMipSize(mip);
            }
        image = std::move(loaded); resources = std::move(loadedResources);
        metadata = parsed; lowResData.swap(thumbnail);
        input.SeekGet(CUtlBuffer::SEEK_HEAD, static_cast<int>(cursor));
        return true;
    }
    catch (const std::bad_alloc &) { return false; }
}
