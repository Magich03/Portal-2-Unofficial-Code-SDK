#include <type_traits>
#ifdef VTF_NATIVE_DECLARATIONS
#include "../../src/third_party/portal2-reference/public/vtf/vtf.h"
#else
#include "vtf/vtf.h"
#endif
static_assert(sizeof(void*)==4,"This check validates only Windows x86");
static_assert(sizeof(IVTFTexture)==4,"Interface must contain only its vptr");
static_assert(sizeof(VtfProcessingOptions)==36,"Processing settings ABI");
#ifdef VTF_NATIVE_DECLARATIONS
static_assert(std::has_virtual_destructor<IVTFTexture>::value,"Native Portal 2 lifetime ABI");
#else
static_assert(!std::has_virtual_destructor<IVTFTexture>::value,"Legacy oracle ABI must stay distinct");
#endif
using InitSignature=bool (IVTFTexture::*)(int,int,int,ImageFormat,int,int,int);
using ConvertSignature=void (IVTFTexture::*)(ImageFormat,bool,bool);
static_assert(std::is_same<decltype(&IVTFTexture::Init),InitSignature>::value,"Init signature");
static_assert(std::is_same<decltype(&IVTFTexture::ConvertImageFormat),ConvertSignature>::value,"Conversion signature");
// Compile representative dispatches as well as the compiler's complete layout.
// No engine object or guessed vtable is instantiated.
bool VTFInterfaceInitProbe(IVTFTexture *texture)
{
    return texture->Init(4,4,1,IMAGE_FORMAT_RGBA8888,0,1,-1);
}
int VTFInterfaceWidthProbe(const IVTFTexture *texture) { return texture->Width(); }
void VTFInterfaceSettingsProbe(IVTFTexture *texture,const VtfProcessingOptions *settings)
{
    texture->SetPostProcessingSettings(settings);
}
