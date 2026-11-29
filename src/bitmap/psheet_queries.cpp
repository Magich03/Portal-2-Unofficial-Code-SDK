#include "bitmap/psheet.h"

namespace
{
const SheetSequenceSample_t defaultSample = {
    { { 0, 0, 1, 1, 0, 0, 1, 1 }, { 0, 0, 1, 1, 0, 0, 1, 1 } }, 1
};
}

bool CSheetExtended::ValidSheetData()
{
    return m_pSheetData != nullptr;
}

int CSheetExtended::GetSheetSequenceCount()
{
    int count = 0;
    if (m_pSheetData)
        for (int i = 0; i < m_pSheetData->m_SheetInfo.Count(); ++i)
            if (!m_pSheetData->m_SheetInfo[i].m_bSequenceIsCopyOfAnotherSequence) ++count;
    return count;
}

int CSheetExtended::GetNthSequenceIndex(int number)
{
    int ordinal = 0;
    if (m_pSheetData)
        for (int i = 0; i < m_pSheetData->m_SheetInfo.Count(); ++i)
            if (!m_pSheetData->m_SheetInfo[i].m_bSequenceIsCopyOfAnotherSequence)
            {
                if (ordinal == number) return i;
                ++ordinal;
            }
    return 0;
}

const SheetSequenceSample_t *CSheetExtended::GetSampleForSequence(float age, float scale, int sequence, bool forceLoop)
{
    return m_pSheetData ? m_pSheetData->GetSampleForSequence(age, scale, sequence, forceLoop) : &defaultSample;
}

float CSheetExtended::GetSequenceTimeSpan(int sequence)
{
    return m_pSheetData && m_pSheetData->m_SheetInfo.IsValidIndex(sequence)
        ? m_pSheetData->m_SheetInfo[sequence].m_flFrameSpan : 0.0f;
}

bool CSheetExtended::SequenceHasAlphaData(int sequence)
{
    return m_pSheetData && m_pSheetData->m_SheetInfo.IsValidIndex(sequence)
        && !(m_pSheetData->m_SheetInfo[sequence].m_SeqFlags & SEQ_FLAG_NO_ALPHA);
}

bool CSheetExtended::SequenceHasColorData(int sequence)
{
    return m_pSheetData && m_pSheetData->m_SheetInfo.IsValidIndex(sequence)
        && !(m_pSheetData->m_SheetInfo[sequence].m_SeqFlags & SEQ_FLAG_NO_COLOR);
}
