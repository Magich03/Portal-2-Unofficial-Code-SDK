#include <type_traits>
#ifdef TEXTURE_NATIVE_DECLARATIONS
#include "../../src/third_party/portal2-reference/public/materialsystem/itexture.h"
#else
#include "materialsystem/itexture.h"
#endif

static_assert(sizeof(void *) == 4, "Only Windows x86 is validated here");
static_assert(sizeof(ITexture) == 4 && sizeof(ITextureRegenerator) == 4, "Texture interface sizes");
static_assert(!std::has_virtual_destructor<ITexture>::value, "Texture uses reference counting");
using RegeneratorSignature = void (ITexture::*)(ITextureRegenerator *, bool);
static_assert(std::is_same<decltype(&ITexture::SetTextureRegenerator), RegeneratorSignature>::value, "Regenerator installation ABI");
#ifdef TEXTURE_NATIVE_DECLARATIONS
using DownloadSignature = void (ITexture::*)(Rect_t *, int);
static_assert(std::is_same<decltype(&ITexture::Download), DownloadSignature>::value, "Native download flags");
using ScratchSignature = bool (ITextureRegenerator::*)() const;
static_assert(std::is_same<decltype(&ITextureRegenerator::HasPreallocatedScratchTexture), ScratchSignature>::value, "Native scratch capability");
void TextureSubTargetProbe(ITexture *texture, const char *name)
{
    texture->AddDownsizedSubTarget(name, 1, MATERIAL_RT_DEPTH_SHARED);
    texture->SetActiveSubTarget(name);
}
IVTFTexture *TextureScratchProbe(ITextureRegenerator *regen)
{
    return regen->HasPreallocatedScratchTexture() ? regen->GetPreallocatedScratchTexture() : nullptr;
}
#else
using DownloadSignature = void (ITexture::*)(Rect_t *);
static_assert(std::is_same<decltype(&ITexture::Download), DownloadSignature>::value, "Legacy download signature");
#endif
void TextureDownloadProbe(ITexture *texture, Rect_t *rect) { texture->Download(rect); }
void TextureRegenerateProbe(ITextureRegenerator *regen, ITexture *texture, IVTFTexture *vtf, Rect_t *rect)
{
    regen->RegenerateTextureBits(texture, vtf, rect);
}
