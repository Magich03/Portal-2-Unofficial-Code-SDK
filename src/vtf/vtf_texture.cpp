#include <algorithm>
#include <cstring>
#include <new>
#include <utility>
#include "vtf_processing.h"
#include "vtf_file.h"
#include "tier1/utlbuffer.h"
#include "mathlib/vector.h"

namespace
{
class CVTFTexture final : public IVTFTexture
{
    CVTFImageStorage image;
    CVTFResources resources;
    VTFFileMetadata metadata;
    std::vector<uint8> thumbnail;
    VTFFileHeaderInfo loadedInfo;
    VtfProcessingOptions options={};
    mutable Vector reflectivity;
    float alphaThreshold=-1, highFrequencyThreshold=-1;

    // Resource offsets describe the last serialized/read file. Mutating pixels
    // or custom resources does not silently replace that file layout.
    void SetStockEntry(uint32 type, bool present)
    {
        auto it=std::find_if(loadedInfo.resources.begin(),loadedInfo.resources.end(),
            [type](const VTFFileResourceInfo &entry){return (entry.tag&~RSRCF_MASK)==type;});
        if(!present){if(it!=loadedInfo.resources.end())loadedInfo.resources.erase(it);}
        else if(it==loadedInfo.resources.end())loadedInfo.resources.push_back({type,0,{}});
    }
    const VTFFileHeaderInfo &FileLayout() const { return loadedInfo; }
public:
    CVTFTexture(){options.cbSize=sizeof(options);loadedInfo.minorVersion=5;}
    ~CVTFTexture() override=default;
    bool Init(int w,int h,int d,ImageFormat f,int flags,int frames,int mips) override
    {if(!image.Init(w,h,d,f,flags,frames,mips))return false;
        metadata.lowResWidth=metadata.lowResHeight=0;thumbnail.clear();loadedInfo.lowResBytes=0;
        SetStockEntry(VTF_LEGACY_RSRC_IMAGE,image.ComputeTotalSize()!=0);return true;}
    void SetBumpScale(float value) override{metadata.bumpScale=value;}
    void SetReflectivity(const Vector &value) override{for(int c=0;c<3;++c)metadata.reflectivity[c]=value[c];}
    void InitLowResImage(int w,int h,ImageFormat f) override
    {
        if(w<0||h<0||w>255||h>255||f<0||f>=NUM_IMAGE_FORMATS)return;
        int size=ImageLoader::GetMemRequired(w,h,1,f,false);if(size<0)return;
        try{std::vector<uint8> data(size);thumbnail.swap(data);metadata.lowResWidth=static_cast<uint8>(w);metadata.lowResHeight=static_cast<uint8>(h);metadata.lowResFormat=f;loadedInfo.lowResBytes=size;SetStockEntry(VTF_LEGACY_RSRC_LOW_RES_IMAGE,size!=0);}catch(const std::bad_alloc&){}
    }
    void *SetResourceData(uint32 type,const void *data,size_t bytes) override
    {type&=~RSRCF_MASK;if(type==VTF_LEGACY_RSRC_IMAGE||type==VTF_LEGACY_RSRC_LOW_RES_IMAGE)return nullptr;void *result=resources.SetResourceData(type,data,bytes);if(result||!bytes){
        // Custom header records may refer to unloaded payloads. Once replaced
        // or deleted, the owned dictionary becomes authoritative for this ID.
        loadedInfo.resources.erase(std::remove_if(loadedInfo.resources.begin(),loadedInfo.resources.end(),
            [type](const VTFFileResourceInfo &entry){return (entry.tag&~RSRCF_MASK)==type;}),loadedInfo.resources.end());}return result;}
    void *GetResourceData(uint32 type,size_t *size) const override{return resources.GetResourceData(type,size);}
    bool HasResourceEntry(uint32 type) const override
    {if(type&RSRCF_MASK)return false;if(resources.HasResourceEntry(type))return true;for(const auto &entry:loadedInfo.resources)if((entry.tag&~RSRCF_MASK)==type)return true;return false;}
    unsigned GetResourceTypes(uint32 *output,int capacity) const override
    {
        std::vector<uint32> types(resources.GetResourceTypes(nullptr,0));resources.GetResourceTypes(types.data(),static_cast<int>(types.size()));
        for(const auto &entry:loadedInfo.resources)types.push_back(entry.tag&~RSRCF_MASK);
        std::sort(types.begin(),types.end());types.erase(std::unique(types.begin(),types.end()),types.end());
        if(output)for(int i=0;i<capacity&&i<static_cast<int>(types.size());++i)output[i]=types[i];return static_cast<unsigned>(types.size());
    }
    bool Unserialize(CUtlBuffer &buffer,bool headerOnly,int skip) override
    {
        const int start=buffer.TellGet();
        try{
            CVTFImageStorage nextImage;CVTFResources nextResources;VTFFileMetadata nextMetadata;VTFFileHeaderInfo nextInfo;std::vector<uint8> nextThumbnail;
            CUtlBuffer header(buffer.Base(),buffer.TellMaxPut(),CUtlBuffer::READ_ONLY);header.SeekGet(CUtlBuffer::SEEK_HEAD,start);
            if(!ReadVTFFileHeader(header,nextImage,nextMetadata,nextInfo))return false;
            if(headerOnly){for(const auto &entry:nextInfo.resources)if(entry.tag&RSRCF_HAS_NO_DATA_CHUNK)if(!nextResources.SetResourceData(entry.tag,entry.inlineData,4))return false;}
            else if(!ReadVTFFile(buffer,nextImage,nextResources,nextMetadata,nextThumbnail,skip))return false;
            image=std::move(nextImage);resources=std::move(nextResources);metadata=nextMetadata;thumbnail.swap(nextThumbnail);loadedInfo=std::move(nextInfo);
            if(headerOnly)buffer.SeekGet(CUtlBuffer::SEEK_HEAD,header.TellGet());return true;
        }catch(const std::bad_alloc&){buffer.SeekGet(CUtlBuffer::SEEK_HEAD,start);return false;}
    }
    bool Serialize(CUtlBuffer &buffer) override
    {
        const int start=buffer.TellPut();if(!WriteVTFFile(buffer,image,resources,metadata,thumbnail.data(),thumbnail.size()))return false;
        CUtlBuffer header(buffer.Base(),buffer.TellMaxPut(),CUtlBuffer::READ_ONLY);header.SeekGet(CUtlBuffer::SEEK_HEAD,start);
        CVTFImageStorage ignoredImage;VTFFileMetadata ignoredMetadata;
        return ReadVTFFileHeader(header,ignoredImage,ignoredMetadata,loadedInfo);
    }
    void LowResFileInfo(int *offset,int *bytes) const override{VTFLowResFileInfo(FileLayout(),offset,bytes);}
    void ImageFileInfo(int frame,int face,int mip,int *offset,int *bytes) const override{VTFImageFileInfo(image,FileLayout(),frame,face,mip,offset,bytes);}
    int FileSize(int skip) const override{return VTFFileSize(image,FileLayout(),skip);}
    int Width() const override{return image.Width();}
    int Height() const override{return image.Height();}
    int Depth() const override{return image.Depth();}
    int MipCount() const override{return image.MipCount();}
    int RowSizeInBytes(int mip) const override{return image.RowSizeInBytes(mip);}
    int FaceSizeInBytes(int mip) const override{return image.FaceSizeInBytes(mip);}
    ImageFormat Format() const override{return image.Format();}
    int FaceCount() const override{return image.FaceCount();}
    int FrameCount() const override{return image.FrameCount();}
    int Flags() const override{return image.Flags();}
    float BumpScale() const override{return metadata.bumpScale;}
    int LowResWidth() const override{return metadata.lowResWidth;}
    int LowResHeight() const override{return metadata.lowResHeight;}
    ImageFormat LowResFormat() const override{return metadata.lowResFormat;}
    const Vector &Reflectivity() const override{reflectivity.Init(metadata.reflectivity[0],metadata.reflectivity[1],metadata.reflectivity[2]);return reflectivity;}
    bool IsCubeMap() const override{return image.IsCubeMap();}
    bool IsNormalMap() const override{return image.IsNormalMap();}
    bool IsVolumeTexture() const override{return image.IsVolumeTexture();}
    void ComputeMipLevelDimensions(int mip,int *w,int *h,int *d) const override{image.ComputeMipLevelDimensions(mip,w,h,d);}
    int ComputeMipSize(int mip) const override{return image.ComputeMipSize(mip);}
    void ComputeMipLevelSubRect(Rect_t *src,int mip,Rect_t *dst) const override{image.ComputeMipLevelSubRect(src,mip,dst);}
    int ComputeFaceSize(int mip) const override{return image.ComputeFaceSize(mip);}
    int ComputeTotalSize() const override{return image.ComputeTotalSize();}
    uint8 *ImageData() override{return image.ImageData();}
    uint8 *ImageData(int frame,int face,int mip) override{return image.ImageData(frame,face,mip);}
    uint8 *ImageData(int frame,int face,int mip,int x,int y,int z) override{return image.ImageData(frame,face,mip,x,y,z);}
    uint8 *LowResImageData() override{return thumbnail.empty()?nullptr:thumbnail.data();}
    void ConvertImageFormat(ImageFormat f,bool dudv,bool ga) override{image.ConvertImageFormat(f,dudv,ga);}
    void GenerateSpheremap(LookDir_t dir) override{image.GenerateSpheremap(dir);}
    void GenerateHemisphereMap(uint8 *output,int w,int h,LookDir_t dir,int frame) override{image.GenerateHemisphereMap(output,w,h,dir,frame);}
    void FixCubemapFaceOrientation() override{image.FixCubemapFaceOrientation();}
    void GenerateMipmaps() override{GenerateVTFMipmaps(image,resources,options,alphaThreshold,highFrequencyThreshold);}
    void PutOneOverMipLevelInAlpha() override{image.PutOneOverMipLevelInAlpha();}
    void PremultAlphaWithMipFraction() override{image.PremultAlphaWithMipFraction(options);}
    void ComputeReflectivity() override{Vector value;if(image.ComputeReflectivity(value))SetReflectivity(value);}
    void ComputeAlphaFlags() override{image.ComputeAlphaFlags(options);}
    bool ConstructLowResImage() override{return ConstructVTFLowResImage(image,metadata,thumbnail);}
    void PostProcess(bool sphere,LookDir_t dir,bool fix,bool loaded) override{PostProcessVTF(image,resources,options,metadata,sphere,dir,fix,loaded,alphaThreshold,highFrequencyThreshold);}
    void MatchCubeMapBorders(int stage,ImageFormat f,bool sky) override{image.MatchCubeMapBorders(stage,f,sky);}
    void SetAlphaTestThreshholds(float base,float high) override{alphaThreshold=base;highFrequencyThreshold=high;}
    bool IsPreTiled() const override{return false;}
    void SetPostProcessingSettings(const VtfProcessingOptions *input) override
    {VtfProcessingOptions next={};if(input)std::memcpy(&next,input,(std::min)(static_cast<size_t>(input->cbSize),sizeof(next)));next.cbSize=sizeof(next);options=next;}
};
}
IVTFTexture *CreateVTFTexture(){try{return new CVTFTexture;}catch(const std::bad_alloc&){return nullptr;}}
void DestroyVTFTexture(IVTFTexture *texture){delete texture;}
