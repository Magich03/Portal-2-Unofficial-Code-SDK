#ifndef VTF_IMAGE_STORAGE_H
#define VTF_IMAGE_STORAGE_H
#include "vtf/vtf.h"
#include <vector>

// Owned image storage for the native texture implementation. The public
// IVTFTexture object will delegate here; this is not an engine ABI interface.
class CVTFImageStorage
{
public:
    bool Init(int width, int height, int depth, ImageFormat format, int flags, int frames, int forcedMips = -1, bool allocateImage = true);
    int Width() const { return m_width; }
    int Height() const { return m_height; }
    int Depth() const { return m_depth; }
    int MipCount() const { return static_cast<int>(m_mipSizes.size()); }
    int FaceCount() const { return m_faces; }
    int FrameCount() const { return m_frames; }
    int Flags() const { return m_flags; }
    ImageFormat Format() const { return m_format; }
    bool IsCubeMap() const { return (m_flags & TEXTUREFLAGS_ENVMAP) != 0; }
    bool IsNormalMap() const { return (m_flags & TEXTUREFLAGS_NORMAL) != 0; }
    bool IsVolumeTexture() const { return m_depth > 1; }
    void ComputeMipLevelDimensions(int mip, int *width, int *height, int *depth) const;
    int ComputeMipSize(int mip) const;
    void ComputeMipLevelSubRect(Rect_t *source, int mip, Rect_t *result) const;
    bool ConvertImageFormat(ImageFormat format, bool normalToDUDV = false, bool normalToDXT5GA = false);
    void PutOneOverMipLevelInAlpha();
    void PremultAlphaWithMipFraction(const VtfProcessingOptions &options);
    void ComputeAlphaFlags(VtfProcessingOptions &options);
    bool ComputeReflectivity(Vector &result);
    bool FixCubemapFaceOrientation();
    bool NormalizeTopMipLevel();
    bool MatchCubeMapBorders(int stage, ImageFormat finalFormat, bool skybox);
    bool GenerateHemisphereMap(uint8 *output, int targetWidth, int targetHeight, LookDir_t lookDir, int frame);
    void GenerateSpheremap(LookDir_t lookDir = LOOK_DOWN_Z);
    bool GenerateMipmaps(const VtfProcessingOptions &options, float alphaThreshold = -1.0f, float highFrequencyThreshold = -1.0f, int lodMipOffset = 0);
    int ComputeFaceSize(int firstMip = 0) const;
    int ComputeTotalSize() const { return m_totalSize; }
    int RowSizeInBytes(int mip) const;
    int FaceSizeInBytes(int mip) const;
    uint8 *ImageData() { return m_bytes.empty() ? nullptr : m_bytes.data(); }
    uint8 *ImageData(int frame, int face, int mip);
    uint8 *ImageData(int frame, int face, int mip, int x, int y, int z = 0);
private:
    int m_width = 0, m_height = 0, m_depth = 0;
    int m_faces = 0, m_frames = 0, m_flags = 0;
    int m_totalSize = 0;
    ImageFormat m_format = IMAGE_FORMAT_UNKNOWN;
    std::vector<int> m_mipSizes;
    std::vector<uint8> m_bytes;
};
#endif
