// Test-only stand-in for the unavailable Xbox XG helper. This validates the
// legacy wrapper's element selection/count/stride, not the original helper.
#include <cstdlib>
extern "C" void __stdcall XGEndianSwapMemory(void *dest, const void *source,
    unsigned endianType, unsigned elementStride, unsigned count) {
    if (dest != source || (endianType != 0x20001 && endianType != 0x40001)) abort();
    const unsigned bytes = endianType >> 16;
    if (elementStride != bytes) abort();
    auto *data = static_cast<unsigned char *>(dest);
    for (unsigned i = 0; i < count; ++i)
        for (unsigned j = 0; j < bytes / 2; ++j) {
            const unsigned a = i * elementStride + j, b = i * elementStride + bytes - j - 1;
            const auto value = data[a]; data[a] = data[b]; data[b] = value;
        }
}
