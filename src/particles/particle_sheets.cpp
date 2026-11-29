#include "bitmap/psheet.h"
#include "particles/particles.h"
#include "particle_dictionary.h"
#include "materialsystem/imaterialvar.h"
#include "tier1/utlbuffer.h"
#include "vtf/vtf.h"
#include <climits>
#include <cmath>
#include "particle_render_data.h"

const SheetSequenceSample_t *GetParticleSheetSample(CSheet *sheet,float age,float ageScale,int sequence)
{
    if(!sheet || !sheet->m_SheetInfo.IsValidIndex(sequence))return nullptr;
    const auto &info=sheet->m_SheetInfo[sequence];
    if(!info.m_pSamples || info.m_nNumFrames==1)return info.m_pSamples;
    const double frame=double(age)*double(ageScale);
    // x87 FISTP produces the integer-indefinite value for invalid/out-of-range
    // input. Its low word is zero; represent that without undefined C++ casts.
    uint32 index=0;
    if(std::isfinite(frame) && frame>=-9223372036854775808.0 && frame<9223372036854775808.0)
        index=static_cast<uint32>(static_cast<int64>(frame));
    if(info.m_SeqFlags&SEQ_FLAG_CLAMP)index=MIN(index,uint32(SEQUENCE_SAMPLE_COUNT-1));
    else index&=SEQUENCE_SAMPLE_COUNT-1;
    return info.m_pSamples+index;
}

void CParticleSystemDefinition::InvalidateSheetSymbol() { m_bSheetSymbolCached = false; }
void CParticleSystemDefinition::CacheSheetSymbol(CUtlSymbol symbol)
{
    m_SheetSymbol = symbol;
    m_bSheetSymbolCached = true;
}
bool CParticleSystemDefinition::IsSheetSymbolCached() const { return m_bSheetSymbolCached; }
CUtlSymbol CParticleSystemDefinition::GetSheetSymbol() const { return m_SheetSymbol; }

void CParticleSystemMgr::ShouldLoadSheets(bool load) { m_bShouldLoadSheets = load; }

CSheet *CParticleSystemMgr::FindOrLoadSheet(CParticleSystemDefinition *definition, bool reload)
{
    if (!m_bShouldLoadSheets) return nullptr;
    if (!reload)
    {
        if (definition->m_bSheetSymbolCached)
        {
            const UtlSymId_t symbol = definition->m_SheetSymbol;
            return symbol == UTL_INVAL_SYMBOL ? nullptr : m_SheetList[symbol];
        }
        definition->CacheSheetSymbol(UTL_INVAL_SYMBOL);
    }
    if (!definition->m_bIsPrecached) return nullptr;
    IMaterial *material = definition->m_Material;
    if (!material) return nullptr;
    static unsigned int baseTextureToken = 0;
    IMaterialVar *variable = material->FindVarFast("$basetexture", &baseTextureToken);
    if (!variable || !variable->IsDefined()) return nullptr;
    ITexture *texture = variable->GetTextureValue();
    if (!texture || texture->IsError()) return nullptr;

    const int previousCount = m_SheetList.GetNumStrings();
    const UtlSymId_t symbol = m_SheetList.AddString(texture->GetName());
    CSheet *sheet = nullptr;
    if (symbol < previousCount && !reload)
        sheet = m_SheetList[symbol];
    else
    {
        size_t bytes = 0;
        const void *data = texture->GetResourceData(VTF_RSRC_SHEET, &bytes);
        if (data && bytes <= INT_MAX)
        {
            CUtlBuffer buffer(data, static_cast<int>(bytes), CUtlBuffer::READ_ONLY);
            sheet = new CSheet(buffer);
        }
        // Native reload replaces the cache entry without destroying the previous
        // sheet; existing collection references may still point to that sheet.
        m_SheetList[symbol] = sheet;
    }
    definition->CacheSheetSymbol(symbol);
    return sheet;
}

void CParticleSystemMgr::FlushAllSheets()
{
    m_SheetList.PurgeAndDeleteElements();
    if (!m_pParticleSystemDictionary) return;
    for (int index = 0; index < m_pParticleSystemDictionary->m_ParticleIdMap.Count(); ++index)
    {
        auto *definition = m_pParticleSystemDictionary->m_ParticleIdMap[index];
        if (definition) definition->InvalidateSheetSymbol();
    }
    auto &names = m_pParticleSystemDictionary->m_ParticleNameMap;
    for (int index = 0; index < names.GetNumStrings(); ++index)
    {
        auto *definition = names[static_cast<UtlSymId_t>(index)];
        if (definition) definition->InvalidateSheetSymbol();
    }
}
