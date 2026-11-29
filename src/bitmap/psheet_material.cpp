#include "bitmap/psheet.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "tier1/utlbuffer.h"
#include "vtf/vtf.h"
#include <climits>

CSheetExtended::CSheetExtended(IMaterial *material) : m_pSheetData(nullptr)
{
    m_Material.Init(material);
    LoadFromMaterial(material);
}

CSheetExtended::~CSheetExtended()
{
    delete m_pSheetData;
}

void CSheetExtended::LoadFromBuffer(CUtlBuffer &buffer)
{
    CSheet *sheet = new CSheet(buffer);
    delete m_pSheetData;
    m_pSheetData = sheet;
}

void CSheetExtended::LoadFromMaterial(IMaterial *material)
{
    if (!material) return;
    bool found = false;
    IMaterialVar *variable = material->FindVar("$basetexture", &found);
    if (!variable || !found || !variable->IsDefined()) return;
    ITexture *texture = variable->GetTextureValue();
    if (!texture || texture->IsError()) return;
    size_t bytes = 0;
    const void *data = texture->GetResourceData(VTF_RSRC_SHEET, &bytes);
    if (!data || bytes > INT_MAX) return;
    CUtlBuffer buffer(data, static_cast<int>(bytes), CUtlBuffer::READ_ONLY);
    LoadFromBuffer(buffer);
}

bool CSheetExtended::IsMaterialDualSequence(IMaterial *material)
{
    if (!material) return false;
    bool found = false;
    IMaterialVar *variable = material->FindVar("$DUALSEQUENCE", &found);
    return variable && found && variable->IsDefined() && variable->GetIntValue() != 0;
}

bool CSheetExtended::IsMaterialSeparateAlphaColorMaterial(IMaterial *material)
{
    if (!IsMaterialDualSequence(material)) return false;
    bool found = false;
    IMaterialVar *variable = material->FindVar("$SEQUENCE_BLEND_MODE", &found);
    return variable && found && variable->IsDefined() && variable->GetIntValue() == 1;
}
