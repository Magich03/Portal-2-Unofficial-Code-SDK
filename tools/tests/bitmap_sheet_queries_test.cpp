// Expose only the sheet's storage to construct query fixtures. Dependency
// headers are included first so their access control is unchanged.
#include "tier1/utlobjectreference.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "tier1/utlvector.h"
#define private public
#include "bitmap/psheet.h"
#undef private
#include <cstdio>
#include <cstdlib>

IMaterialSystem *materials = nullptr;

static bool Write(FILE *out, const void *p, size_t bytes) { return fwrite(p, 1, bytes, out) == bytes; }
int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    static_assert(sizeof(CSheetExtended) == 8, "Windows x86 preview layout");
    CSheetExtended sheet(nullptr);
    int empty[] = { sheet.ValidSheetData(), sheet.GetSheetSequenceCount(), sheet.GetNthSequenceIndex(-1), sheet.GetNthSequenceIndex(0) };
    if (!Write(out, empty, sizeof(empty))) return 4;
    const float emptySpan = sheet.GetSequenceTimeSpan(0);
    if (!Write(out, &emptySpan, sizeof(emptySpan)) ||
        !Write(out, sheet.GetSampleForSequence(17, 5, 4, true), sizeof(SheetSequenceSample_t))) return 5;

    for (int test = 0; test < 32; ++test)
    {
        delete sheet.m_pSheetData;
        sheet.m_pSheetData = new CSheet;
        auto &entries = sheet.m_pSheetData->m_SheetInfo;
        entries.SetCount(16);
        for (int i = 0; i < 16; ++i)
        {
            auto &entry = entries[i];
            entry = CSheet::SheetInfo_t{};
            entry.m_SeqFlags = (test + i) % 8;
            entry.m_nNumFrames = 1;
            entry.m_flFrameSpan = float(i + test) * 0.25f;
            if (i && ((i + test) % 3 == 0))
            {
                entry.m_pSamples = entries[0].m_pSamples;
                entry.m_bSequenceIsCopyOfAnotherSequence = true;
            }
            else
            {
                entry.m_pSamples = new SheetSequenceSample_t[1]{};
                entry.m_pSamples->m_fBlendFactor = float(i) * 0.125f;
                entry.m_pSamples->m_TextureCoordData[0].m_fLeft_U0 = float(test) * 0.25f;
            }
        }
        int head[] = { sheet.ValidSheetData(), sheet.GetSheetSequenceCount() };
        if (!Write(out, head, sizeof(head))) return 6;
        for (int i = -2; i < 20; ++i)
        {
            const int ordinal = sheet.GetNthSequenceIndex(i);
            if (!Write(out, &ordinal, sizeof(ordinal))) return 7;
        }
        for (int i = 0; i < 16; ++i)
        {
            int flags[] = { sheet.SequenceHasAlphaData(i), sheet.SequenceHasColorData(i) };
            const float span = sheet.GetSequenceTimeSpan(i);
            if (!Write(out, flags, sizeof(flags)) || !Write(out, &span, sizeof(span)) ||
                !Write(out, sheet.GetSampleForSequence(127.5f, 17, i, true), sizeof(SheetSequenceSample_t))) return 8;
        }
    }
#ifdef BITMAP_SOURCE_TEST
    if (sheet.SequenceHasAlphaData(-1) || sheet.SequenceHasColorData(99) || sheet.GetSequenceTimeSpan(99) != 0) return 9;
#endif
    return fclose(out) ? 10 : 0;
}
