// Opt-in native VTF boundary check. Creates only a temporary procedural texture.
#include "cbase.h"
#include "igamesystem.h"
#include "tier0/icommandline.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "texture_group_names.h"
#include "vtf/vtf.h"

namespace
{
class NativeVtfRegenerator : public ITextureRegenerator
{
public:
    int calls = 0;
    bool valid = true;
    void RegenerateTextureBits(ITexture *, IVTFTexture *texture, Rect_t *) override
    {
        ++calls;
        const bool layout = texture && texture->Width()==4 && texture->Height()==4 &&
            texture->Depth()==1 && texture->FrameCount()==1 && texture->FaceCount()==1 &&
            texture->MipCount()==1 && texture->Format()==IMAGE_FORMAT_BGRA8888 &&
            texture->ComputeTotalSize()==64 && texture->RowSizeInBytes(0)==16 &&
            !texture->IsCubeMap() && !texture->IsVolumeTexture() && !texture->IsPreTiled();
        valid = valid && layout;
        if(!layout) return;
        uint8 *pixels=texture->ImageData(0,0,0);
        valid = valid && pixels && pixels==texture->ImageData();
        if(pixels) V_memset(pixels,0x7f,64);
    }
    void Release() override {} // Static test object outlives the temporary texture.
} s_regenerator;

void RunNativeVtfRegression()
{
    IVTFTexture *owned=CreateVTFTexture();
    const bool naturalMips=owned && owned->Init(4,4,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_NOMIP|TEXTUREFLAGS_NOLOD,1) &&
        owned->MipCount()==3 && owned->ComputeTotalSize()==84;
    bool sourceOk=naturalMips && owned->Init(4,4,1,IMAGE_FORMAT_RGBA8888,TEXTUREFLAGS_NOMIP|TEXTUREFLAGS_NOLOD,1,1);
    sourceOk=sourceOk && owned->MipCount()==1 && owned->ComputeTotalSize()==64 && owned->ImageData()!=nullptr;
    DestroyVTFTexture(owned);
    s_regenerator.calls=0;s_regenerator.valid=true;
    ITexture *texture=materials->CreateProceduralTexture("_p2sdk_native_vtf_regression",TEXTURE_GROUP_OTHER,
        4,4,IMAGE_FORMAT_BGRA8888,TEXTUREFLAGS_PROCEDURAL|TEXTUREFLAGS_NOMIP|TEXTUREFLAGS_NOLOD|TEXTUREFLAGS_EIGHTBITALPHA);
    if(!texture || texture->IsError())
    {
        Warning("[p2sdk-vtf-test] FAIL: procedural texture unavailable; source=%d\n",sourceOk);
        return;
    }
    texture->SetTextureRegenerator(&s_regenerator);
    texture->Download();
    texture->SetTextureRegenerator(nullptr);
    texture->DecrementReferenceCount();
    texture->DeleteIfUnreferenced();
    Msg("[p2sdk-vtf-test] %s: source=%d natural-mips=%d engine-callbacks=%d engine-layout=%d\n",
        sourceOk && s_regenerator.calls>0 && s_regenerator.valid ? "PASS":"FAIL",
        sourceOk,naturalMips,s_regenerator.calls,s_regenerator.valid);
}

class NativeVtfRegressionSystem : public CAutoGameSystemPerFrame
{
    bool ran=false;
public:
    NativeVtfRegressionSystem():CAutoGameSystemPerFrame("Native VTF boundary regression"){}
    void LevelInitPreEntity() override {ran=false;}
    void Update(float) override
    {
        if(ran || !CommandLine()->FindParm("-p2sdk-test-vtf") || !engine->IsInGame() || gpGlobals->curtime<2.0f)return;
        ran=true;RunNativeVtfRegression();
    }
} s_nativeVtfRegression;
}
