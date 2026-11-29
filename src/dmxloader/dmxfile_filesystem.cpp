#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include "tier1/strtools.h"
#include "dmxloader/dmxloader.h"
#include <limits>
#include <string>

namespace {
std::string ResolveFilename(IFileSystem &fs, const char *filename, const char *pathID)
{
    if (pathID || V_IsAbsolutePath(filename))
        return filename;
    char directory[MAX_PATH];
    if (!fs.GetCurrentDirectory(directory, sizeof(directory)))
        return filename;
    return std::string(directory) + "/" + filename;
}

struct ScopedFile
{
    IFileSystem &fs;
    FileHandle_t handle;
    ~ScopedFile() { if (handle) fs.Close(handle); }
};
}

bool UnserializeDMX(const char *filename, const char *pathID, bool text, CDmxElement **root)
{
    if (!root) return false;
    *root = nullptr;
    IFileSystem *fs = g_pFullFileSystem;
    if (!fs || !filename || !*filename) return false;
    const std::string resolved = ResolveFilename(*fs, filename, pathID);
    ScopedFile file{*fs, fs->Open(resolved.c_str(), "rb", pathID)};
    if (!file.handle) return false;
    const unsigned size = fs->Size(file.handle);
    if (!size || size > unsigned(std::numeric_limits<int>::max())) return false;
    CUtlBuffer buffer(0, 0, text ? CUtlBuffer::TEXT_BUFFER : 0);
    buffer.EnsureCapacity(int(size));
    if (buffer.Size() < int(size)) return false;
    if (fs->Read(buffer.Base(), int(size), file.handle) != int(size)) return false;
    buffer.SeekPut(CUtlBuffer::SEEK_HEAD, int(size));
    return UnserializeDMX(buffer, root, filename);
}

bool SerializeDMX(const char *filename, const char *pathID, bool text, CDmxElement *root)
{
    IFileSystem *fs = g_pFullFileSystem;
    if (!fs || !filename || !*filename || !root) return false;
    // Validate and encode before opening, so invalid graphs do not truncate files.
    CUtlBuffer buffer(0, 0, text ? CUtlBuffer::TEXT_BUFFER : 0);
    if (!SerializeDMX(buffer, root, filename)) return false;
    const std::string resolved = ResolveFilename(*fs, filename, pathID);
    ScopedFile file{*fs, fs->Open(resolved.c_str(), "wb", pathID)};
    if (!file.handle) return false;
    const int size = buffer.TellPut();
    if (fs->Write(buffer.Base(), size, file.handle) != size) return false;
    fs->Flush(file.handle);
    return fs->IsOk(file.handle);
}
