#include "tier1/utlbuffer.h"
#include "tier1/strtools.h"
#include "dmxfile_internal.h"
#include <cstdio>

bool ReadDMXHeaderSize(CUtlBuffer &buffer, int &bytes, int *encodingVersion)
{
    bytes = 0;
    const int remaining = buffer.GetBytesRemaining();
    if (!buffer.IsValid() || remaining <= 0) return false;
    const char *data = static_cast<const char *>(buffer.Base()) + buffer.TellGet();
    CUtlBuffer header(data, remaining, CUtlBuffer::READ_ONLY | CUtlBuffer::TEXT_BUFFER);
    char fields[168], encoding[64], format[64];
    int version = 0, formatVersion = 0;
    bool parsed = header.ParseToken("<!-- dmx", "-->", fields, sizeof(fields)) &&
        sscanf(fields, "encoding %63s %d format %63s %d", encoding, &version, format, &formatVersion) == 4;
    if (parsed)
    {
        if (V_stricmp(encoding, buffer.IsText() ? "keyvalues2" : "binary")) return false;
        // The text grammar is version-independent in the reference loader.
        // Binary versions 2-5 use dictionaries with version-specific widths.
        if (!buffer.IsText() && (version < 2 || version > 5)) return false;
    }
    else
    {
        header.SeekGet(CUtlBuffer::SEEK_HEAD, 0);
        if (!buffer.IsText() || !header.ParseToken("<!-- DMXVersion", "-->", fields, sizeof(fields))) return false;
        if (V_stricmp(fields, "keyvalues2_v1") && V_stricmp(fields, "keyvalues2_flat_v1")) return false;
    }
    if(encodingVersion)*encodingVersion=version;
    bytes = header.TellGet();
    if (!buffer.IsText())
    {
        // Binary encodings terminate their complete header with a NUL byte.
        while (bytes < remaining && data[bytes]) ++bytes;
        if (bytes == remaining) return false;
        ++bytes;
    }
    return true;
}
