// Attribute value storage is owned by the DMX context. Destructors release
// only the secondary allocations owned by strings, binary blocks and arrays.
#include "dmxloader/dmxattribute.h"
CUtlSymbolTableLargeMT CDmxAttribute::s_AttributeNameSymbols;
CDmxAttribute::CDmxAttribute(const char *name)
    : m_Type(AT_UNKNOWN), m_Name(s_AttributeNameSymbols.AddString(name)), m_pData(nullptr) {}
CDmxAttribute::CDmxAttribute(CUtlSymbolLarge name)
    : m_Type(AT_UNKNOWN), m_Name(name), m_pData(nullptr) {}
CDmxAttribute::~CDmxAttribute() { FreeDataMemory(); }
const char *CDmxAttribute::GetName() const { return m_Name.String(); }
void CDmxAttribute::SetName(const char *name) { m_Name = s_AttributeNameSymbols.Find(name); }
const char *CDmxAttribute::GetTypeString() const { return s_pAttributeTypeName[m_Type]; }
void CDmxAttribute::FreeDataMemory() {
    switch (m_Type) {
    case AT_STRING: Destruct(static_cast<CUtlString*>(m_pData)); break;
    case AT_VOID: Destruct(static_cast<CUtlBinaryBlock*>(m_pData)); break;
    case AT_ELEMENT_ARRAY: Destruct(static_cast<CUtlVector<CDmxElement*>*>(m_pData)); break;
    case AT_INT_ARRAY: Destruct(static_cast<CUtlVector<int>*>(m_pData)); break;
    case AT_FLOAT_ARRAY: Destruct(static_cast<CUtlVector<float>*>(m_pData)); break;
    case AT_BOOL_ARRAY: Destruct(static_cast<CUtlVector<bool>*>(m_pData)); break;
    case AT_STRING_ARRAY: Destruct(static_cast<CUtlVector<CUtlString>*>(m_pData)); break;
    case AT_VOID_ARRAY: Destruct(static_cast<CUtlVector<CUtlBinaryBlock>*>(m_pData)); break;
    case AT_TIME_ARRAY: Destruct(static_cast<CUtlVector<DmeTime_t>*>(m_pData)); break;
    case AT_COLOR_ARRAY: Destruct(static_cast<CUtlVector<Color>*>(m_pData)); break;
    case AT_VECTOR2_ARRAY: Destruct(static_cast<CUtlVector<Vector2D>*>(m_pData)); break;
    case AT_VECTOR3_ARRAY: Destruct(static_cast<CUtlVector<Vector>*>(m_pData)); break;
    case AT_VECTOR4_ARRAY: Destruct(static_cast<CUtlVector<Vector4D>*>(m_pData)); break;
    case AT_QANGLE_ARRAY: Destruct(static_cast<CUtlVector<QAngle>*>(m_pData)); break;
    case AT_QUATERNION_ARRAY: Destruct(static_cast<CUtlVector<Quaternion>*>(m_pData)); break;
    case AT_VMATRIX_ARRAY: Destruct(static_cast<CUtlVector<VMatrix>*>(m_pData)); break;
    default: break;
    }
    m_Type = AT_UNKNOWN;
}
void CDmxAttribute::AllocateDataMemory(DmAttributeType_t type) {
    FreeDataMemory();
    m_Type = type;
    m_pData = DMXAlloc(AttributeDataSize(type));
}
void CDmxAttribute::SetValue(const char *value) {
    AllocateDataMemory(AT_STRING);
    Construct(static_cast<CUtlString*>(m_pData))->Set(value);
}
void CDmxAttribute::SetValue(char *value) { SetValue(static_cast<const char*>(value)); }
void CDmxAttribute::SetValue(const void *value, size_t length) {
    AllocateDataMemory(AT_VOID);
    Construct(static_cast<CUtlBinaryBlock*>(m_pData))->Set(value, static_cast<int>(length));
}
int CDmxAttribute::GetArrayCount() const {
    if (!m_pData) return 0;
    switch (m_Type) {
    case AT_ELEMENT_ARRAY: return static_cast<const CUtlVector<CDmxElement*>*>(m_pData)->Count();
    case AT_INT_ARRAY: return static_cast<const CUtlVector<int>*>(m_pData)->Count();
    case AT_FLOAT_ARRAY: return static_cast<const CUtlVector<float>*>(m_pData)->Count();
    case AT_BOOL_ARRAY: return static_cast<const CUtlVector<bool>*>(m_pData)->Count();
    case AT_STRING_ARRAY: return static_cast<const CUtlVector<CUtlString>*>(m_pData)->Count();
    case AT_VOID_ARRAY: return static_cast<const CUtlVector<CUtlBinaryBlock>*>(m_pData)->Count();
    case AT_TIME_ARRAY: return static_cast<const CUtlVector<DmeTime_t>*>(m_pData)->Count();
    case AT_COLOR_ARRAY: return static_cast<const CUtlVector<Color>*>(m_pData)->Count();
    case AT_VECTOR2_ARRAY: return static_cast<const CUtlVector<Vector2D>*>(m_pData)->Count();
    case AT_VECTOR3_ARRAY: return static_cast<const CUtlVector<Vector>*>(m_pData)->Count();
    case AT_VECTOR4_ARRAY: return static_cast<const CUtlVector<Vector4D>*>(m_pData)->Count();
    case AT_QANGLE_ARRAY: return static_cast<const CUtlVector<QAngle>*>(m_pData)->Count();
    case AT_QUATERNION_ARRAY: return static_cast<const CUtlVector<Quaternion>*>(m_pData)->Count();
    case AT_VMATRIX_ARRAY: return static_cast<const CUtlVector<VMatrix>*>(m_pData)->Count();
    default: return 0;
    }
}
