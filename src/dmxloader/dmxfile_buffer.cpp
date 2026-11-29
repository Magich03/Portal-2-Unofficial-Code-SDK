#include "tier1/utlbuffer.h"
#include "dmxloader/dmxloader.h"
#include "dmxfile_internal.h"

bool SerializeDMX(CUtlBuffer &buffer, CDmxElement *root, const char *filename)
{
    (void)filename;
    if (!root || !buffer.IsValid())
        return false;
    return buffer.IsText() ? WriteDMXKeyValues2(buffer, root) : WriteDMXBinary5(buffer, root);
}

bool UnserializeDMX(CUtlBuffer &buffer, CDmxElement **root, const char *filename)
{
    (void)filename;
    if (!root)
        return false;
    *root = nullptr;
    if (!buffer.IsValid())
        return false;
    // The native API selects encoding from the caller's buffer mode and rejects
    // mismatched headers. Version-specific readers validate before constructing.
    return buffer.IsText() ? ReadDMXKeyValues2(buffer, root) : ReadDMXBinary(buffer, root);
}
