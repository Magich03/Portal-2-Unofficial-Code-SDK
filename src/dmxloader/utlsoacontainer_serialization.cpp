#include "dmxloader/dmxelement.h"
#include "dmxloader/utlsoacontainer_serialization.h"
#include "tier1/utlsoacontainer.h"
#include <climits>
#include <cstring>

// Version 1 stores each field contiguously, including the four-lane padding.
// Constant fields occupy one quad, regardless of the container dimensions.
bool SerializeCSOAContainer(const CSOAContainer *c, CDmxElement *root)
{
    if (!c || !root || c->NumCols() <= 0 || c->NumRows() <= 0 || c->NumSlices() <= 0 ||
        (!c->m_pDataMemory && !c->m_pConstantDataMemory)) return false;
    bool any = false;
    for (int i = 0; i < MAX_SOA_FIELDS; ++i)
    {
        if (c->m_nDataType[i] < ATTRDATATYPE_NONE || c->m_nDataType[i] >= ATTRDATATYPE_COUNT) return false;
        any |= c->m_nDataType[i] != ATTRDATATYPE_NONE;
    }
    if (!any || c->DataMemorySize() / sizeof(float) > INT_MAX ||
        c->ConstantMemorySize() / sizeof(float) > INT_MAX) return false;
    root->SetValue("version", 1);
    root->SetValue("num_columns", c->NumCols());
    root->SetValue("num_rows", c->NumRows());
    root->SetValue("num_slices", c->NumSlices());
    root->SetValue("field_present_mask", static_cast<int>(c->m_nFieldPresentMask));
    root->SetValue("thread_mode", static_cast<int>(c->m_eThreadMode));
    CUtlVector<int> &types = root->AddAttribute("attribute_types")->GetArrayForEdit<int>();
    types.SetCount(MAX_SOA_FIELDS);
    for (int i = 0; i < MAX_SOA_FIELDS; ++i) types[i] = c->m_nDataType[i];
    CUtlVector<float> &data = root->AddAttribute("memory_data")->GetArrayForEdit<float>();
    CUtlVector<float> &constants = root->AddAttribute("constant_data")->GetArrayForEdit<float>();
    data.SetCount(static_cast<int>(c->DataMemorySize() / sizeof(float)));
    constants.SetCount(static_cast<int>(c->ConstantMemorySize() / sizeof(float)));
    size_t dataOffset = 0, constantOffset = 0;
    for (int i = 0; i < MAX_SOA_FIELDS; ++i)
    {
        if (c->m_nDataType[i] == ATTRDATATYPE_NONE) continue;
        const size_t bytes = c->AttributeMemorySize(i);
        const bool allocated = c->HasAllocatedMemory(i);
        size_t &offset = allocated ? dataOffset : constantOffset;
        float *dest = allocated ? data.Base() : constants.Base();
        memcpy(reinterpret_cast<unsigned char *>(dest) + offset, c->m_pAttributePtrs[i], bytes);
        offset += bytes;
    }
    return true;
}

bool UnserializeCSOAContainer(const CSOAContainer *container, const CDmxElement *root)
{
    // The historical public declaration is const, although this operation loads
    // the destination. Keep its link signature; callers must supply a mutable object.
    if (!container || !root) return false;
    CSOAContainer *c = const_cast<CSOAContainer *>(container);
    const int version = root->GetValue<int>("version", -1);
    if (version == -1) return false;
    c->Purge();
    if (version != 1) return false;
    const int cols = root->GetValue<int>("num_columns", 0);
    const int rows = root->GetValue<int>("num_rows", 0);
    const int slices = root->GetValue<int>("num_slices", 0);
    const uint32 mask = static_cast<uint32>(root->GetValue<int>("field_present_mask", 0));
    const int mode = root->GetValue<int>("thread_mode", -1);
    const CDmxAttribute *dataAttr = root->GetAttribute("memory_data");
    const CDmxAttribute *constantAttr = root->GetAttribute("constant_data");
    if (cols <= 0 || cols > INT_MAX - 3 || rows <= 0 || slices <= 0 ||
        mode < -1 || mode > 3 || !dataAttr || !constantAttr ||
        dataAttr->GetType() != AT_FLOAT_ARRAY || constantAttr->GetType() != AT_FLOAT_ARRAY) return false;
    const CUtlVector<int> &types = root->GetArray<int>("attribute_types");
    int fieldTypes[MAX_SOA_FIELDS];
    unsigned long long dataBytes = 0, constantBytes = 0;
    bool any = false;
    for (int i = 0; i < MAX_SOA_FIELDS; ++i)
    {
        const int type = i < types.Count() ? types[i] : ATTRDATATYPE_NONE;
        fieldTypes[i] = type;
        if (type < ATTRDATATYPE_NONE || type >= ATTRDATATYPE_COUNT) return false;
        if (type == ATTRDATATYPE_NONE) continue;
        any = true;
        const unsigned size = type == ATTRDATATYPE_4V ? 12 : type == ATTRDATATYPE_POINTER ? sizeof(void *) : 4;
        if (mask & (uint32(1) << i))
        {
            unsigned long long bytes = static_cast<unsigned long long>((cols + 3) & ~3) * rows;
            if (bytes > INT_MAX / size / static_cast<unsigned>(slices)) return false;
            dataBytes += bytes * slices * size;
        }
        else constantBytes += 4 * size;
    }
    const CUtlVector<float> &data = dataAttr->GetArray<float>();
    const CUtlVector<float> &constants = constantAttr->GetArray<float>();
    if (!any || dataBytes > INT_MAX || dataBytes != static_cast<unsigned long long>(data.Count()) * 4 ||
        constantBytes != static_cast<unsigned long long>(constants.Count()) * 4) return false;
    for (int i = 0; i < MAX_SOA_FIELDS; ++i)
        c->SetAttributeType(i, static_cast<EAttributeDataType>(fieldTypes[i]), (mask & (uint32(1) << i)) != 0);
    c->AllocateData(cols, rows, slices);
    c->SetThreadMode(static_cast<SOAThreadMode_t>(mode));
    if (dataBytes) memcpy(c->m_pDataMemory, data.Base(), static_cast<size_t>(dataBytes));
    if (constantBytes) memcpy(c->m_pConstantDataMemory, constants.Base(), static_cast<size_t>(constantBytes));
    return true;
}
