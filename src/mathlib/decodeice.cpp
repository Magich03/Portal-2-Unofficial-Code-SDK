#include "mathlib/IceKey.h"
#include <cstring>

void DecodeICE(unsigned char *buffer, int size, const unsigned char *key)
{
    if (!key || size < 8) return;
    IceKey cipher(0);
    cipher.set(key);
    // Only complete blocks are encrypted; the trailing bytes stay untouched.
    // A bounded temporary also supports in-place decoding without a size-based
    // stack allocation.
    for (int offset=0; offset <= size-8; offset+=8)
    {
        unsigned char decoded[8];
        cipher.decrypt(buffer+offset, decoded);
        std::memcpy(buffer+offset, decoded, sizeof(decoded));
    }
}
