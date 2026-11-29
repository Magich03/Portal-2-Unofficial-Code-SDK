#ifndef VTF_FILE_H
#define VTF_FILE_H
#include "vtf_image_storage.h"
#include "vtf_resources.h"

struct VTFFileMetadata
{
    float reflectivity[3] = {1, 1, 1};
    float bumpScale = 1;
    unsigned short startFrame = 0;
    unsigned char lowResWidth = 0, lowResHeight = 0;
    ImageFormat lowResFormat = IMAGE_FORMAT_UNKNOWN;
};

// File resource records retain offsets without dereferencing unloaded payloads.
struct VTFFileResourceInfo
{
    uint32 tag = 0, value = 0;
    uint8 inlineData[4] = {};
};
struct VTFFileHeaderInfo
{
    uint32 minorVersion = 0, headerSize = 0, headerEnd = 0;
    int storedMipCount = 0, lowResBytes = 0;
    std::vector<VTFFileResourceInfo> resources;
};

// Read metadata and resource records without allocating image pixels. The image
// exposes its natural mip layout; payload offsets may lie beyond this buffer.
bool ReadVTFFileHeader(CUtlBuffer &input, CVTFImageStorage &image,
    VTFFileMetadata &metadata, VTFFileHeaderInfo &fileInfo);

// Native file queries use the texture's current six-face/natural-mip layout.
// They describe modern serialization; legacy extra-face payloads are handled
// separately by the reader rather than changing the native query contract.
void VTFLowResFileInfo(const VTFFileHeaderInfo &info, int *offset, int *size);
bool VTFImageFileInfo(const CVTFImageStorage &image, const VTFFileHeaderInfo &info,
    int frame, int face, int mip, int *offset, int *size);
int VTFFileSize(const CVTFImageStorage &image, const VTFFileHeaderInfo &info, int skipMips = 0);

// PC 7.5 serialization. Input image storage is frame/face-major; the file is
// mip-major, smallest mip first. No host structure padding is written.
bool WriteVTFFile(CUtlBuffer &output, CVTFImageStorage &image, const CVTFResources &resources,
    const VTFFileMetadata &metadata, const void *lowResData, size_t lowResSize);

// PC 7.0-7.5 load, optionally omitting the largest mip levels. All destinations
// and the input cursor remain unchanged on validation failure.
bool ReadVTFFile(CUtlBuffer &input, CVTFImageStorage &image, CVTFResources &resources,
    VTFFileMetadata &metadata, std::vector<uint8> &lowResData, int skipMipLevels = 0);
#endif
