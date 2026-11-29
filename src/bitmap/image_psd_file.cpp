// PSD filename APIs resolve content through the engine filesystem service.
#include "bitmap/psd.h"
#include "bitmap/bitmap.h"
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include <limits>
namespace {
bool ReadPSD(const char *name, const char *pathID, CUtlBuffer &buffer) {
    IFileSystem *fs = g_pFullFileSystem;
    if (!fs || !name) return false;
    FileHandle_t file = fs->Open(name, "rb", pathID);
    if (!file) return false;
    struct CloseFile {
        IFileSystem *fs; FileHandle_t file;
        ~CloseFile() { fs->Close(file); }
    } close{fs, file};
    const unsigned size = fs->Size(file);
    if (size > unsigned(std::numeric_limits<int>::max())) return false;
    buffer.EnsureCapacity(int(size));
    if (buffer.Size() < int(size)) return false;
    if (fs->Read(buffer.Base(), int(size), file) != int(size)) return false;
    buffer.SeekPut(CUtlBuffer::SEEK_HEAD, int(size));
    return buffer.IsValid();
}
}
bool IsPSDFile(const char *name, const char *pathID) {
    CUtlBuffer buffer;
    return ReadPSD(name, pathID, buffer) && IsPSDFile(buffer);
}
bool PSDGetInfo(const char *name, const char *pathID, int *width, int *height,
    ImageFormat *format, float *gamma) {
    CUtlBuffer buffer;
    return ReadPSD(name, pathID, buffer) && PSDGetInfo(buffer, width, height, format, gamma);
}
bool PSDReadFileRGBA8888(const char *name, const char *pathID, Bitmap_t &bitmap) {
    CUtlBuffer buffer;
    return ReadPSD(name, pathID, buffer) && PSDReadFileRGBA8888(buffer, bitmap);
}
