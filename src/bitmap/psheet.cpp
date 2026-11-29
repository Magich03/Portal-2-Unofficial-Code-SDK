#include "bitmap/psheet.h"
#include "tier1/utlbuffer.h"
#include "mathlib/mathlib.h"
#include <cmath>
#include <cstdint>
#include <vector>

CSheet::CSheet() = default;

CSheet::~CSheet()
{
    for (int i = 0; i < m_SheetInfo.Count(); ++i)
        if (!m_SheetInfo[i].m_bSequenceIsCopyOfAnotherSequence)
            delete[] m_SheetInfo[i].m_pSamples;
}

CSheet::CSheet(CUtlBuffer &buf)
{
    const int version = buf.GetInt();
    const int count = buf.GetInt();
    if (!buf.IsValid() || version < 0 || version > 1 || count < 0 || count > 65536)
        return;
    const int images = version == 0 ? 1 : MAX_IMAGES_PER_FRAME_ON_DISK;
    m_SheetInfo.SetCount(count < 64 ? 64 : count);
    for (int i = 0; i < m_SheetInfo.Count(); ++i) m_SheetInfo[i] = SheetInfo_t{};

    for (int sequence = 0; sequence < count; ++sequence)
    {
        const int index = buf.GetInt();
        const int flags = buf.GetInt();
        const int frames = buf.GetInt();
        const float span = buf.GetFloat();
        if (!buf.IsValid() || index < 0 || index >= 65536 || frames < 1 || frames > 32767 ||
            !std::isfinite(span) || span < 1.0f || span >= 2147483648.0f)
            return;
        const int oldCount = m_SheetInfo.Count();
        if (index >= oldCount)
        {
            m_SheetInfo.SetCount(index + 1);
            for (int i = oldCount; i <= index; ++i) m_SheetInfo[i] = SheetInfo_t{};
        }

        std::vector<SheetSequenceSample_t> input(frames);
        std::vector<float> positions(frames), values(frames);
        float elapsed = 0.0f;
        // The native reader truncates the on-disk span before normalization.
        const float inverseSpan = 1.0f / static_cast<int>(span);
        for (int frame = 0; frame < frames; ++frame)
        {
            const float duration = buf.GetFloat();
            if (!std::isfinite(duration) || duration <= 0.0f) return;
            positions[frame] = (inverseSpan * elapsed) * SEQUENCE_SAMPLE_COUNT;
            values[frame] = static_cast<float>(frame);
            for (int image = 0; image < images; ++image)
            {
                const float left = buf.GetFloat(), top = buf.GetFloat();
                const float right = buf.GetFloat(), bottom = buf.GetFloat();
                if (image < MAX_IMAGES_PER_FRAME_IN_MEMORY)
                {
                    auto &uv = input[frame].m_TextureCoordData[image];
                    uv.m_fLeft_U0 = left; uv.m_fTop_V0 = top;
                    uv.m_fRight_U0 = right; uv.m_fBottom_V0 = bottom;
                }
            }
            if (!buf.IsValid()) return;
            if (images == 1) input[frame].CopyFirstFrameToOthers();
            elapsed += duration;
            if (!std::isfinite(elapsed)) return;
        }

        auto &info = m_SheetInfo[index];
        delete[] info.m_pSamples;
        info = SheetInfo_t{};
        info.m_SeqFlags = static_cast<uint8>(flags);
        info.m_nNumFrames = static_cast<int16>(frames);
        info.m_flFrameSpan = elapsed;
        const int samples = frames == 1 ? 1 : SEQUENCE_SAMPLE_COUNT;
        info.m_pSamples = new SheetSequenceSample_t[samples]{};
        for (int i = 0; i < samples; ++i)
        {
            float a, b, blend;
            GetInterpolationData(positions.data(), values.data(), frames, SEQUENCE_SAMPLE_COUNT,
                static_cast<float>(i), !(flags & SEQ_FLAG_CLAMP), &a, &b, &blend);
            auto &sample = info.m_pSamples[i];
            sample.m_fBlendFactor = blend;
            for (int image = 0; image < MAX_IMAGES_PER_FRAME_IN_MEMORY; ++image)
            {
                const auto &first = input[static_cast<int>(a)].m_TextureCoordData[image];
                const auto &second = input[static_cast<int>(b)].m_TextureCoordData[image];
                sample.m_TextureCoordData[image] = {first.m_fLeft_U0, first.m_fTop_V0,
                    first.m_fRight_U0, first.m_fBottom_V0, second.m_fLeft_U0, second.m_fTop_V0,
                    second.m_fRight_U0, second.m_fBottom_V0};
            }
        }
    }

    int first = -1;
    for (int i = 0; i < m_SheetInfo.Count(); ++i)
        if (m_SheetInfo[i].m_pSamples) { first = i; break; }
    if (first == -1) return;
    for (int i = 0; i < m_SheetInfo.Count(); ++i)
        if (!m_SheetInfo[i].m_pSamples)
        {
            auto &info = m_SheetInfo[i];
            info.m_pSamples = m_SheetInfo[first].m_pSamples;
            info.m_SeqFlags = m_SheetInfo[first].m_SeqFlags;
            info.m_nNumFrames = m_SheetInfo[first].m_nNumFrames;
            info.m_bSequenceIsCopyOfAnotherSequence = true;
            // Native aliases keep their initialized zero frame span.
        }
}

const SheetSequenceSample_t *CSheet::GetSampleForSequence(float age, float scale, int sequence, bool forceLoop)
{
    if (!m_SheetInfo.IsValidIndex(sequence)) return nullptr;
    const auto &info = m_SheetInfo[sequence];
    if (!info.m_pSamples || info.m_nNumFrames == 1) return info.m_pSamples;
    const double position = static_cast<double>(age) * scale;
    if (!std::isfinite(position) || position < -2147483648.0 || position >= 2147483648.0)
        return nullptr;
    unsigned index = static_cast<unsigned>(static_cast<int>(position));
    if ((info.m_SeqFlags & SEQ_FLAG_CLAMP) && !forceLoop)
        index = index < SEQUENCE_SAMPLE_COUNT ? index : SEQUENCE_SAMPLE_COUNT - 1;
    else
        index &= SEQUENCE_SAMPLE_COUNT - 1;
    return info.m_pSamples + index;
}
