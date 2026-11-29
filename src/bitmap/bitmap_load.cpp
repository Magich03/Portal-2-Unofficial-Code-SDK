// Native bitmap format detection and buffer loading.
#include "bitmap/bitmap.h"
#include "bitmap/psd.h"
#include "bitmap/tgaloader.h"
#include "tier1/utlbuffer.h"
#include <cstdint>
#include <cstring>
BitmapFileType_t LoadBitmapFile(CUtlBuffer &buffer, Bitmap_t *bitmap)
{
    if (!bitmap || !buffer.IsValid()) return BITMAP_FILE_TYPE_UNKNOWN;
    if (IsPSDFile(buffer))
        return PSDReadFileRGBA8888(buffer, *bitmap) ? BITMAP_FILE_TYPE_PSD : BITMAP_FILE_TYPE_UNKNOWN;
    if (buffer.GetBytesRemaining() >= 3) {
        const auto *signature = static_cast<const unsigned char *>(buffer.PeekGet());
        if (signature[0] == 'P' && (signature[1] == 'F' || signature[1] == 'f') && signature[2] == '\n') {
            int width, height; ImageFormat format;
            if (!PFMGetInfo_AndAdvanceToTextureBits(buffer, width, height, format) || width <= 0 || height <= 0)
                return BITMAP_FILE_TYPE_UNKNOWN;
            const unsigned bytes = format == IMAGE_FORMAT_R32F ? 4 : 12;
            const std::uint64_t required = std::uint64_t(width) * height * bytes;
            if (required > unsigned(buffer.GetBytesRemaining())) return BITMAP_FILE_TYPE_UNKNOWN;
            Bitmap_t result; result.Init(width, height, format);
            if (!result.IsValid()) return BITMAP_FILE_TYPE_UNKNOWN;
            for (int y = height - 1; y >= 0; --y)
                buffer.Get(result.GetPixel(0, y), width * bytes);
            bitmap->MakeLogicalCopyOf(result, true);
            return BITMAP_FILE_TYPE_PFM;
        }
    }
    const int cursor = buffer.TellGet();
    int width, height; ImageFormat format; float gamma;
    if (buffer.GetBytesRemaining() < TGALoader::TGAHeaderSize()) return BITMAP_FILE_TYPE_UNKNOWN;
    const bool recognized = TGALoader::GetInfo(buffer, &width, &height, &format, &gamma);
    buffer.SeekGet(CUtlBuffer::SEEK_HEAD, cursor);
    if (!recognized) return BITMAP_FILE_TYPE_UNKNOWN;
    CUtlMemory<unsigned char> rgba;
    if (!TGALoader::LoadRGBA8888(buffer, rgba, width, height)) return BITMAP_FILE_TYPE_UNKNOWN;
    Bitmap_t result; result.Init(width, height, format);
    if (!result.IsValid() || !ImageLoader::ConvertImageFormat(rgba.Base(), IMAGE_FORMAT_RGBA8888,
        result.GetBits(), format, width, height)) return BITMAP_FILE_TYPE_UNKNOWN;
    bitmap->MakeLogicalCopyOf(result, true);
    return BITMAP_FILE_TYPE_TGA;
}
