#include "bitmap/psd.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <initializer_list>

static void BE32(unsigned char *p, std::uint32_t v)
{
    for (int i = 0; i < 4; ++i) p[i] = static_cast<unsigned char>(v >> (24 - 8 * i));
}
int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb");
    if (!out) return 3;
    const std::uint32_t dimensions[] = {0, 1, 256, 30000, 0x7fffffff, 0xffffffff};
    const int channels[] = {0, 1, 3, 4, 56};
    const int modes[] = {0, 1, 3, 9};
    for (auto w : dimensions) for (auto h : dimensions)
    for (int channel : channels) for (int mode : modes)
    for (int variant = 0; variant < 5; ++variant) for (int prefix : {0, 7})
    {
        unsigned char header[26] = {'8', 'B', 'P', 'S', 0, 1};
        header[13] = channel; header[23] = 8; header[25] = mode;
        BE32(header + 14, h); BE32(header + 18, w);
        if (variant == 1) header[0] = '9';
        if (variant == 2) header[5] = 2;
        if (variant >= 3) header[23] = variant == 3 ? 16 : 32;
        CUtlBuffer b(0, 0, 0);
        unsigned char marker[7] = {1, 2, 3, 4, 5, 6, 7};
        b.Put(marker, prefix); b.Put(header, sizeof(header));
        b.SeekGet(CUtlBuffer::SEEK_HEAD, prefix);
        int width = -7, height = -9;
        ImageFormat format = IMAGE_FORMAT_UNKNOWN;
        float gamma = -1;
        int identified = IsPSDFile(b), identifiedCursor = b.TellGet();
        int ok = PSDGetInfo(b, &width, &height, &format, &gamma);
        if (identified != (variant == 0) || ok != identified || identifiedCursor != prefix || b.TellGet() != prefix) return 4;
        if (ok) {
            if (static_cast<std::uint32_t>(width) != w || static_cast<std::uint32_t>(height) != h ||
                format != (channel == 3 ? IMAGE_FORMAT_RGB888 : IMAGE_FORMAT_RGBA8888) || gamma != 2.2f) return 5;
        } else if (width != -7 || height != -9 || format != IMAGE_FORMAT_UNKNOWN || gamma != -1) return 6;
        int record[8] = {identified, identifiedCursor, ok, b.TellGet(), width, height, format, 0};
        memcpy(record + 7, &gamma, 4);
        if (fwrite(record, sizeof(record), 1, out) != 1) return 7;
#ifdef BITMAP_SOURCE_TEST
        if (variant == 0) for (int length = 0; length < 26; ++length) {
            CUtlBuffer shortBuffer(0, 0, 0); shortBuffer.Put(header, length);
            int sw = -7, sh = -9; ImageFormat sf = IMAGE_FORMAT_UNKNOWN; float sg = -1;
            if (IsPSDFile(shortBuffer) || PSDGetInfo(shortBuffer, &sw, &sh, &sf, &sg) ||
                shortBuffer.TellGet() != 0 || !shortBuffer.IsValid() || sw != -7 || sh != -9 || sf != IMAGE_FORMAT_UNKNOWN || sg != -1) return 8;
        }
#endif
    }
    if (fclose(out)) return 9;
    puts("PSD headers: 7200 exact cases; dimensions, channels, modes, rejection and cursor preservation passed.");
}
