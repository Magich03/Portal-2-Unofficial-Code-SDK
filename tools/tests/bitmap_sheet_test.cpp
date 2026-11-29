#include "bitmap/psheet.h"
#include "tier1/utlbuffer.h"
#include <cstdio>

// The legacy archive groups CSheet with material preview helpers. This test
// never constructs CSheetExtended or calls any material-system operation.
IMaterialSystem *materials = nullptr;

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    FILE *out = fopen(argv[1], "wb"); if (!out) return 3;
    static_assert(sizeof(CSheet) == 24 && sizeof(CSheet::SheetInfo_t) == 12 && sizeof(SheetSequenceSample_t) == 68, "Windows x86 sheet layout");
#ifdef BITMAP_SOURCE_TEST
    static_assert(SEQUENCE_SAMPLE_COUNT == 512, "Native Portal 2 sample count");
#else
    static_assert(SEQUENCE_SAMPLE_COUNT == 1024, "Legacy oracle sample count");
#endif
    for (int test = 0; test < 8; ++test)
    {
        CUtlBuffer buffer;
        buffer.PutInt(test % 2); buffer.PutInt(3);
        const int indices[] = { 2, 0, 65 }, frames[] = { 1, 3, 7 };
        for (int sequence = 0; sequence < 3; ++sequence)
        {
            buffer.PutInt(indices[sequence]); buffer.PutInt(test);
            buffer.PutInt(frames[sequence]);
            float span = 0;
            for (int frame = 0; frame < frames[sequence]; ++frame) span += 1 << (frame % 3);
            buffer.PutFloat(span);
            for (int frame = 0; frame < frames[sequence]; ++frame)
            {
                buffer.PutFloat(float(1 << (frame % 3)));
                for (int image = 0; image < (test % 2 ? 4 : 1); ++image)
                    for (int uv = 0; uv < 4; ++uv)
                        buffer.PutFloat((sequence * 32 + frame * 4 + image + uv * 0.25f) / 128.0f);
            }
        }
        CSheet sheet(buffer);
        if (!buffer.IsValid() || buffer.TellGet() != buffer.TellPut() || sheet.m_SheetInfo.Count() != 66) return 4;
        const int selected[] = { 0, 1, 2, 65 };
        for (int index : selected)
        {
            const auto &info = sheet.m_SheetInfo[index];
            int metadata[3] = { info.m_SeqFlags, info.m_bSequenceIsCopyOfAnotherSequence, info.m_nNumFrames };
            if (fwrite(metadata, sizeof(metadata), 1, out) != 1 || fwrite(&info.m_flFrameSpan, 4, 1, out) != 1) return 5;
            if (index == 1 && (info.m_pSamples != sheet.m_SheetInfo[0].m_pSamples || !info.m_bSequenceIsCopyOfAnotherSequence)) return 6;
            for (int i = 0; i < 512; ++i)
            {
                // Compare identical phases: native i corresponds to legacy 2*i.
                const int offset = info.m_nNumFrames == 1 ? 0 : i * (SEQUENCE_SAMPLE_COUNT / 512);
                if (fwrite(info.m_pSamples + offset, sizeof(SheetSequenceSample_t), 1, out) != 1) return 7;
                if (sheet.GetSampleForSequence(float(offset), 1.0f, index, false) != info.m_pSamples + offset) return 8;
            }
            if (info.m_nNumFrames != 1)
            {
                if (sheet.GetSampleForSequence(float(SEQUENCE_SAMPLE_COUNT + 3), 1, index, true) != info.m_pSamples + 3) return 9;
                const int end = (test & SEQ_FLAG_CLAMP) ? SEQUENCE_SAMPLE_COUNT - 1 : 3;
                if (sheet.GetSampleForSequence(float(SEQUENCE_SAMPLE_COUNT + 3), 1, index, false) != info.m_pSamples + end) return 10;
            }
        }
    }
#ifdef BITMAP_SOURCE_TEST
    CSheet empty;
    if (empty.GetSampleForSequence(0, 1, -1, false) || empty.GetSampleForSequence(0, 1, 0, false)) return 11;
    CUtlBuffer truncated;
    truncated.PutInt(1); truncated.PutInt(1);
    CSheet invalid(truncated);
    if (invalid.GetSampleForSequence(0, 1, 0, false)) return 12;
#endif
    return fclose(out) ? 13 : 0;
}
