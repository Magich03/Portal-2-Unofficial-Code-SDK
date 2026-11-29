#pragma once
class CUtlBuffer;
class CDmxElement;
bool ReadDMXHeaderSize(CUtlBuffer &buffer, int &bytes, int *encodingVersion = nullptr);
// Internal version-specific reader; public dispatch is added with text support.
bool ReadDMXBinary(CUtlBuffer &buffer, CDmxElement **root);
bool WriteDMXBinary5(CUtlBuffer &buffer, CDmxElement *root);
bool WriteDMXKeyValues2(CUtlBuffer &buffer, CDmxElement *root);
bool ReadDMXKeyValues2(CUtlBuffer &buffer, CDmxElement **root);
