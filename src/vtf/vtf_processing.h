#ifndef VTF_PROCESSING_H
#define VTF_PROCESSING_H
#include "vtf_image_storage.h"
#include "vtf_resources.h"
struct VTFFileMetadata;

// Resource-aware processing shared by the eventual native texture object.
bool GenerateVTFMipmaps(CVTFImageStorage &image, const CVTFResources &resources,
    const VtfProcessingOptions &options, float alphaThreshold = -1.0f,
    float highFrequencyThreshold = -1.0f);
bool ConstructVTFLowResImage(CVTFImageStorage &image, const VTFFileMetadata &metadata,
    std::vector<uint8> &lowResData);
// Applies the PC processing sequence and commits pixels/options/reflectivity
// together. Unsupported input or allocation failure leaves all three intact.
bool PostProcessVTF(CVTFImageStorage &image, const CVTFResources &resources,
    VtfProcessingOptions &options, VTFFileMetadata &metadata,
    bool generateSpheremap, LookDir_t lookDir = LOOK_DOWN_Z,
    bool allowFixCubemapOrientation = true, bool loadedMipLevels = false,
    float alphaThreshold = -1.0f, float highFrequencyThreshold = -1.0f);
#endif
