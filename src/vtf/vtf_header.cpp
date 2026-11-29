#include "vtf/vtf.h"

int VTFFileHeaderSize(int major, int minor)
{
    if (major == -1) major = VTF_MAJOR_VERSION;
    if (minor == -1) minor = VTF_MINOR_VERSION;
    // These are wire-format read sizes, independent of the host compiler's
    // padding. Extended headers include room for the resource dictionary.
    if (major == VTF_X360_MAJOR_VERSION) return 60 + 4 * 8;
    if (major != 7 || minor < 0 || minor > 5) return 0;
    if (minor <= 1) return 64;
    if (minor == 2) return 80;
    return 80 + 32 * 8;
}
