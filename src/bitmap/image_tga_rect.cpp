// Allocation-free TGA creation and subrectangle updates.
#include <algorithm>
#include <climits>
#include <cstdint>
#include "bitmap/tgawriter.h"
#include "filesystem.h"
namespace {
int PixelBytes(ImageFormat f) {
    return f == IMAGE_FORMAT_I8 ? 1 : f == IMAGE_FORMAT_BGR888 ? 3 : f == IMAGE_FORMAT_BGRA8888 ? 4 : 0;
}
struct File {
    IFileSystem *fs; FileHandle_t handle;
    ~File() { if (handle) fs->Close(handle); }
};
}
bool TGAWriter::WriteDummyFileNoAlloc(const char *name, int width, int height, ImageFormat format)
{
    auto *fs = g_pFullFileSystem;
    if (!fs || !name || width < 0 || height < 0) return false;
    File file{fs, fs->Open(name, "wb", nullptr)};
    if (!file.handle) return false;
    const int bytes = PixelBytes(format);
    if (!bytes || std::uint64_t(width) * height > (INT_MAX - 18) / bytes) return false;
    unsigned char header[18] = {};
    header[2] = bytes == 1 ? 1 : 2;
    header[12] = static_cast<unsigned char>(width); header[13] = static_cast<unsigned char>(unsigned(width) >> 8);
    header[14] = static_cast<unsigned char>(height); header[15] = static_cast<unsigned char>(unsigned(height) >> 8);
    header[16] = static_cast<unsigned char>(bytes * 8); header[17] = 32;
    if (fs->Write(header, 18, file.handle) != 18) return false;
    const unsigned char zeros[4096] = {};
    int remaining = width * height * bytes;
    while (remaining) {
        const int count = (std::min)(remaining, int(sizeof(zeros)));
        if (fs->Write(zeros, count, file.handle) != count) return false;
        remaining -= count;
    }
    return true;
}
bool TGAWriter::WriteRectNoAlloc(unsigned char *source, const char *name,
    int x, int y, int width, int height, int stride, ImageFormat format)
{
    auto *fs = g_pFullFileSystem;
    if (!fs || !name || !source || x < 0 || y < 0 || width < 0 || height < 0) return false;
    File file{fs, fs->Open(name, "r+b", nullptr)};
    if (!file.handle) return false;
    unsigned char header[18];
    if (fs->Read(header, 18, file.handle) != 18) return false;
    const int bytes = PixelBytes(format);
    if (!bytes || header[16] != bytes * 8) return false;
    const int fileWidth = header[12] | (int(header[13]) << 8);
    const int fileHeight = header[14] | (int(header[15]) << 8);
    if (x > fileWidth || width > fileWidth - x || y > fileHeight || height > fileHeight - y) return false;
    if (std::uint64_t(fileWidth) * fileHeight > (INT_MAX - 18) / bytes) return false;
    // This API expresses the source stride in pixels, unlike WriteTGAFile.
    const std::int64_t sourceStep = std::int64_t(stride) * bytes;
    if (height > 1 && (sourceStep * (height - 1) > PTRDIFF_MAX || sourceStep * (height - 1) < PTRDIFF_MIN)) return false;
    for (int row = 0; row < height; ++row) {
        fs->Seek(file.handle, 18 + ((y + row) * fileWidth + x) * bytes, FILESYSTEM_SEEK_HEAD);
        if (fs->Write(source + ptrdiff_t(row * sourceStep), width * bytes, file.handle) != width * bytes) return false;
    }
    return true;
}

namespace {
float FeatherAxis(int global, int local, int fileSize, int size, int guard) {
    if (global < guard || global > fileSize - guard) return 1.0f;
    if (local < guard * 2) return float(local) / (float(guard) * 2.0f);
    if (local > size) return 1.0f - float(local - size) / (float(guard) * 2.0f);
    return 1.0f;
}
}
bool TGAWriter::WriteRectNoAllocFeather(unsigned char *source, const char *name,
    int x, int y, int width, int height, int guardWidth, int guardHeight, int stride, ImageFormat format)
{
    auto *fs = g_pFullFileSystem;
    if (!fs || !name || !source || width < 0 || height < 0 || guardWidth < 0 || guardHeight < 0) return false;
    const std::int64_t totalWidth = std::int64_t(width) + 2LL * guardWidth;
    const std::int64_t totalHeight = std::int64_t(height) + 2LL * guardHeight;
    if (totalWidth > INT_MAX || totalHeight > INT_MAX) return false;
    File file{fs, fs->Open(name, "r+b", nullptr)};
    if (!file.handle) return false;
    unsigned char header[18];
    if (fs->Read(header, 18, file.handle) != 18) return false;
    const int bytes = PixelBytes(format);
    if (!bytes || header[16] != bytes * 8) return false;
    const int fileWidth = header[12] | (int(header[13]) << 8);
    const int fileHeight = header[14] | (int(header[15]) << 8);
    if (std::uint64_t(fileWidth) * fileHeight > (INT_MAX - 18) / bytes) return false;
    for (int row = 0; row < totalHeight; ++row) {
        unsigned char pixel[4] = {};
        const std::int64_t gy = std::int64_t(y) - guardHeight + row;
        for (int column = 0; column < totalWidth; ++column) {
            const std::int64_t gx = std::int64_t(x) - guardWidth + column;
            if (gx < 0 || gy < 0 || gx >= fileWidth || gy >= fileHeight) continue;
            const std::int64_t sourceOffset = (std::int64_t(row) * stride + column) * bytes;
            if (sourceOffset > PTRDIFF_MAX || sourceOffset < PTRDIFF_MIN) return false;
            const int offset = 18 + (int(gy) * fileWidth + int(gx)) * bytes;
            fs->Seek(file.handle, offset, FILESYSTEM_SEEK_HEAD);
            // The reference always reads three color bytes, even for I8/BGRA.
            const int available = int(fs->Size(file.handle)) - offset;
            const int expected = (std::min)(3, available);
            if (expected <= 0 || fs->Read(pixel, 3, file.handle) != expected) return false;
            const float weight = FeatherAxis(int(gx), column, fileWidth, width, guardWidth) *
                FeatherAxis(int(gy), row, fileHeight, height, guardHeight);
            const auto *input = source + ptrdiff_t(sourceOffset);
            for (int c = 0; c < (std::min)(bytes, 3); ++c)
                pixel[c] = static_cast<unsigned char>(int(float(input[c]) * weight + float(pixel[c])));
            // Additive, truncating accumulation; alpha remains zero as in reference.
            fs->Seek(file.handle, -3, FILESYSTEM_SEEK_CURRENT);
            if (fs->Write(pixel, bytes, file.handle) != bytes) return false;
        }
    }
    return true;
}
