#include "bitmap/texturepacker.h"
#include <cstdio>
#include <vector>

static unsigned state = 0x17283109;
static unsigned Next() { state = state * 1664525u + 1013904223u; return state; }

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb");
    if (!out) return 3;
    static_assert(sizeof(CTexturePacker) == 36, "Windows x86 packer ABI");
    for (int test = 0; test < 64; ++test)
    {
        const int width = 16 + (test % 8) * 19, height = 16 + (test / 8) * 23;
        CTexturePacker packer(width, height, test % 5);
        std::vector<int> live;
        for (int op = 0; op < 256; ++op)
        {
            int record[8] = { 0, -1, 0, 0, 0, 0, packer.GetPageWidth(), packer.GetPageHeight() };
            if (op % 63 == 62)
            {
                packer.Clear(); live.clear(); record[0] = 2;
            }
            else if (!live.empty() && (Next() % 4 == 0))
            {
                const unsigned index = Next() % live.size();
                record[0] = 1; record[1] = live[index];
                record[2] = packer.RemoveRect(live[index]);
                if (!record[2]) return 4;
                live.erase(live.begin() + index);
            }
            else
            {
                // Nonzero input coordinates must not affect placement.
                Rect_t rect = { -91, 123, 1 + int(Next() % (width + 3)), 1 + int(Next() % (height + 3)) };
                // Deliberately exercise equal split remainders and repeated small allocations.
                if (op % 7 == 0) rect.width = rect.height = 3;
                const int node = packer.InsertRect(rect);
                record[1] = node;
                if (node >= 0)
                {
                    const auto &entry = packer.GetEntry(node);
                    record[2] = entry.rc.x; record[3] = entry.rc.y;
                    record[4] = entry.rc.width; record[5] = entry.rc.height;
                    if (!entry.bInUse || entry.rc.width != rect.width || entry.rc.height != rect.height ||
                        entry.rc.x < 0 || entry.rc.y < 0 || entry.rc.x + rect.width > width || entry.rc.y + rect.height > height)
                        return 5;
                    for (int other : live)
                    {
                        const Rect_t &r = packer.GetEntry(other).rc;
                        if (r.x < entry.rc.x + rect.width && r.x + r.width > entry.rc.x &&
                            r.y < entry.rc.y + rect.height && r.y + r.height > entry.rc.y) return 6;
                    }
                    // Avoid the legacy root-removal invalid-parent dereference.
                    if (node != 0) live.push_back(node);
                }
            }
            if (fwrite(record, sizeof(record), 1, out) != 1) return 7;
        }
    }
#ifdef BITMAP_SOURCE_TEST
    CTexturePacker packer(32, 32);
    Rect_t full = {0, 0, 32, 32};
    if (packer.InsertRect(full) != 0 || !packer.RemoveRect(0) || packer.InsertRect(full) != 0) return 8;
    if (packer.RemoveRect(-1) || packer.RemoveRect(65536) || packer.InsertRect(full, 65536) != -1) return 9;
    full.width = 0;
    if (packer.InsertRect(full) != -1) return 10;
#endif
    return fclose(out) ? 11 : 0;
}
