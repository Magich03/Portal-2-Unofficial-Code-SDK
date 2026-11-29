#include "vtf/vtf.h"
#include <cstdio>
#include <climits>
#include <cstddef>
#include <type_traits>
static_assert(sizeof(VtfProcessingOptions)==36,"Native processing options size");
static_assert(offsetof(VtfProcessingOptions,flags0)==4,"Native options flags");
static_assert(offsetof(VtfProcessingOptions,fDecayExponentBase)==16,"Native decay layout");
static_assert(offsetof(VtfProcessingOptions,fullAlphaAtMipLevel)==32,"Native alpha layout");
static_assert(TEXTUREFLAGS_SRGB==0x80000 && TEXTUREFLAGS_DEFAULT_POOL==0x100000 && TEXTUREFLAGS_MOST_MIPS==0x10000000,"Native texture flag values");
static_assert(IMAGE_FORMAT_DEFAULT==-2 && CUBEMAP_FACE_COUNT==6,"Shared enum values");
static_assert(sizeof(ResourceEntryInfo)==8,"Wire resource entry size");
int main(int argc,char **argv)
{
    if(argc!=2) return 1;
    FILE *out=fopen(argv[1],"wb"); if(!out) return 2;
    const int majors[]={INT_MIN,-2,-1,0,6,7,8,0x360,0x333,INT_MAX,9};
    const int minors[]={INT_MIN,-2,-1,0,1,2,3,4,5,6,7,8,INT_MAX};
    for(int major:majors) for(int minor:minors) {
        const int value=VTFFileHeaderSize(major,minor);
        if(fwrite(&value,4,1,out)!=1) return 3;
    }
    if(fclose(out)) return 4;
    puts("143 version pairs and native declaration checks passed.");
}
