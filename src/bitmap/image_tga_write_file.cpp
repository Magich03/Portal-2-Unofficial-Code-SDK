// Filename serialization through the mounted engine filesystem.
#include "bitmap/tgawriter.h"
#include "filesystem.h"
#include <vector>
#include <climits>

bool TGAWriter::WriteTGAFile(const char *name, int width, int height,
    ImageFormat format, const uint8 *source, int stride)
{
    auto *filesystem = g_pFullFileSystem;
    if (!filesystem || !name || !source || width < 0 || height < 0) return false;
    const int bytes = format == IMAGE_FORMAT_I8 ? 1 : format == IMAGE_FORMAT_BGR888 ? 3 :
        (format == IMAGE_FORMAT_RGBA8888 || format == IMAGE_FORMAT_BGRA8888) ? 4 : 0;
    FileHandle_t file = filesystem->Open(name, "wb", nullptr);
    if (!file) return false;
    struct CloseFile {
        IFileSystem *filesystem; FileHandle_t file;
        ~CloseFile() { filesystem->Close(file); }
    } close{filesystem, file};
    if (!bytes || width > INT_MAX / bytes) return false;
    unsigned char header[18] = {};
    header[2] = bytes == 1 ? 1 : 2;
    header[12] = static_cast<unsigned char>(width);
    header[13] = static_cast<unsigned char>(unsigned(width) >> 8);
    header[14] = static_cast<unsigned char>(height);
    header[15] = static_cast<unsigned char>(unsigned(height) >> 8);
    header[16] = static_cast<unsigned char>(bytes * 8); header[17] = 32;
    if (filesystem->Write(header, sizeof(header), file) != sizeof(header)) return false;
    const int rowBytes = width * bytes;
    std::vector<unsigned char> row(format == IMAGE_FORMAT_RGBA8888 ? rowBytes : 0);
    for (int y = 0; y < height; ++y) {
        const auto *pixels = source + static_cast<ptrdiff_t>(y) * stride;
        if (format == IMAGE_FORMAT_RGBA8888) {
            if (!ImageLoader::ConvertImageFormat(pixels, format, row.data(), IMAGE_FORMAT_BGRA8888, width, 1)) return false;
            pixels = row.data();
        }
        if (filesystem->Write(pixels, rowBytes, file) != rowBytes) return false;
    }
    return true;
}
