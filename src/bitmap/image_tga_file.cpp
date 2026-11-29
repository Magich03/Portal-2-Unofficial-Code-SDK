// Filename entry points use mounted engine content through the filesystem service.
#include "bitmap/tgaloader.h"
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include <limits>
namespace {
bool ReadImage(const char *name, CUtlMemory<unsigned char> &data, int requested = -1)
{
    IFileSystem *filesystem = g_pFullFileSystem;
    if (!filesystem || !name) return false;
    FileHandle_t file = filesystem->Open(name, "rb", nullptr);
    if (!file) return false;
    struct CloseFile {
        IFileSystem *filesystem; FileHandle_t file;
        ~CloseFile() { filesystem->Close(file); }
    } close{filesystem, file};
    unsigned bytes = requested < 0 ? filesystem->Size(file) : unsigned(requested);
    if (bytes > unsigned(std::numeric_limits<int>::max())) return false;
    data.EnsureCapacity(int(bytes));
    if (data.NumAllocated() < int(bytes)) return false;
    filesystem->Seek(file, 0, FILESYSTEM_SEEK_HEAD);
    return filesystem->Read(data.Base(), int(bytes), file) == int(bytes);
}
}
bool TGALoader::GetInfo(const char *name, int *width, int *height, ImageFormat *format, float *gamma)
{
    CUtlMemory<unsigned char> data;
    if (!ReadImage(name, data, TGAHeaderSize())) return false;
    CUtlBuffer buffer(data.Base(), data.NumAllocated(), CUtlBuffer::READ_ONLY);
    return GetInfo(buffer, width, height, format, gamma);
}
bool TGALoader::LoadRGBA8888(const char *name, CUtlMemory<unsigned char> &output, int &width, int &height)
{
    CUtlMemory<unsigned char> data;
    if (!ReadImage(name, data)) return false;
    CUtlBuffer buffer(data.Base(), data.NumAllocated(), CUtlBuffer::READ_ONLY);
    return LoadRGBA8888(buffer, output, width, height);
}
bool TGALoader::Load(unsigned char *output, const char *name, int width, int height,
    ImageFormat format, float gamma, bool mipmap)
{
    CUtlMemory<unsigned char> data;
    if (!ReadImage(name, data)) return false;
    CUtlBuffer buffer(data.Base(), data.NumAllocated(), CUtlBuffer::READ_ONLY);
    return Load(output, buffer, width, height, format, gamma, mipmap);
}
