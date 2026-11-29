// DMX values use the shared Portal 2 buffer serialization format.
#include "dmxloader/dmxattribute.h"
#include "tier1/utlbufferutil.h"

void CDmxAttribute::AllocateDataMemory_AndConstruct(DmAttributeType_t type) {
    AllocateDataMemory(type);
    switch (type) {
    case AT_ELEMENT: Construct(static_cast<CDmxElement**>(m_pData)); break;
    case AT_INT: Construct(static_cast<int*>(m_pData)); break;
    case AT_FLOAT: Construct(static_cast<float*>(m_pData)); break;
    case AT_BOOL: Construct(static_cast<bool*>(m_pData)); break;
    case AT_STRING: Construct(static_cast<CUtlString*>(m_pData)); break;
    case AT_VOID: Construct(static_cast<CUtlBinaryBlock*>(m_pData)); break;
    case AT_TIME: Construct(static_cast<DmeTime_t*>(m_pData)); break;
    case AT_COLOR: Construct(static_cast<Color*>(m_pData)); break;
    case AT_VECTOR2: Construct(static_cast<Vector2D*>(m_pData)); break;
    case AT_VECTOR3: Construct(static_cast<Vector*>(m_pData)); break;
    case AT_VECTOR4: Construct(static_cast<Vector4D*>(m_pData)); break;
    case AT_QANGLE: Construct(static_cast<QAngle*>(m_pData)); break;
    case AT_QUATERNION: Construct(static_cast<Quaternion*>(m_pData)); break;
    case AT_VMATRIX: Construct(static_cast<VMatrix*>(m_pData)); break;
    case AT_ELEMENT_ARRAY: Construct(static_cast<CUtlVector<CDmxElement*>*>(m_pData)); break;
    case AT_INT_ARRAY: Construct(static_cast<CUtlVector<int>*>(m_pData)); break;
    case AT_FLOAT_ARRAY: Construct(static_cast<CUtlVector<float>*>(m_pData)); break;
    case AT_BOOL_ARRAY: Construct(static_cast<CUtlVector<bool>*>(m_pData)); break;
    case AT_STRING_ARRAY: Construct(static_cast<CUtlVector<CUtlString>*>(m_pData)); break;
    case AT_VOID_ARRAY: Construct(static_cast<CUtlVector<CUtlBinaryBlock>*>(m_pData)); break;
    case AT_TIME_ARRAY: Construct(static_cast<CUtlVector<DmeTime_t>*>(m_pData)); break;
    case AT_COLOR_ARRAY: Construct(static_cast<CUtlVector<Color>*>(m_pData)); break;
    case AT_VECTOR2_ARRAY: Construct(static_cast<CUtlVector<Vector2D>*>(m_pData)); break;
    case AT_VECTOR3_ARRAY: Construct(static_cast<CUtlVector<Vector>*>(m_pData)); break;
    case AT_VECTOR4_ARRAY: Construct(static_cast<CUtlVector<Vector4D>*>(m_pData)); break;
    case AT_QANGLE_ARRAY: Construct(static_cast<CUtlVector<QAngle>*>(m_pData)); break;
    case AT_QUATERNION_ARRAY: Construct(static_cast<CUtlVector<Quaternion>*>(m_pData)); break;
    case AT_VMATRIX_ARRAY: Construct(static_cast<CUtlVector<VMatrix>*>(m_pData)); break;
    default: break;
    }
}
bool CDmxAttribute::Serialize(CUtlBuffer &buffer) const {
    switch (m_Type) {
    case AT_INT: return ::Serialize(buffer, GetValue<int>());
    case AT_FLOAT: return ::Serialize(buffer, GetValue<float>());
    case AT_BOOL: return ::Serialize(buffer, GetValue<bool>());
    case AT_STRING: return ::Serialize(buffer, GetValue<CUtlString>());
    case AT_VOID: return ::Serialize(buffer, GetValue<CUtlBinaryBlock>());
    case AT_TIME: return ::Serialize(buffer, GetValue<DmeTime_t>());
    case AT_COLOR: return ::Serialize(buffer, GetValue<Color>());
    case AT_VECTOR2: return ::Serialize(buffer, GetValue<Vector2D>());
    case AT_VECTOR3: return ::Serialize(buffer, GetValue<Vector>());
    case AT_VECTOR4: return ::Serialize(buffer, GetValue<Vector4D>());
    case AT_QANGLE: return ::Serialize(buffer, GetValue<QAngle>());
    case AT_QUATERNION: return ::Serialize(buffer, GetValue<Quaternion>());
    case AT_VMATRIX: return ::Serialize(buffer, GetValue<VMatrix>());
    case AT_INT_ARRAY: return ::Serialize(buffer, GetArray<int>());
    case AT_FLOAT_ARRAY: return ::Serialize(buffer, GetArray<float>());
    case AT_BOOL_ARRAY: return ::Serialize(buffer, GetArray<bool>());
    case AT_STRING_ARRAY: return ::Serialize(buffer, GetArray<CUtlString>());
    case AT_VOID_ARRAY: return ::Serialize(buffer, GetArray<CUtlBinaryBlock>());
    case AT_TIME_ARRAY: return ::Serialize(buffer, GetArray<DmeTime_t>());
    case AT_COLOR_ARRAY: return ::Serialize(buffer, GetArray<Color>());
    case AT_VECTOR2_ARRAY: return ::Serialize(buffer, GetArray<Vector2D>());
    case AT_VECTOR3_ARRAY: return ::Serialize(buffer, GetArray<Vector>());
    case AT_VECTOR4_ARRAY: return ::Serialize(buffer, GetArray<Vector4D>());
    case AT_QANGLE_ARRAY: return ::Serialize(buffer, GetArray<QAngle>());
    case AT_QUATERNION_ARRAY: return ::Serialize(buffer, GetArray<Quaternion>());
    case AT_VMATRIX_ARRAY: return ::Serialize(buffer, GetArray<VMatrix>());
    default: return false; // Element links are encoded by the graph serializer.
    }
}
bool CDmxAttribute::Unserialize(DmAttributeType_t type, CUtlBuffer &buffer) {
    AllocateDataMemory_AndConstruct(type);
    switch (type) {
    case AT_INT: return ::Unserialize(buffer, *static_cast<int*>(m_pData));
    case AT_FLOAT: return ::Unserialize(buffer, *static_cast<float*>(m_pData));
    case AT_BOOL: return ::Unserialize(buffer, *static_cast<bool*>(m_pData));
    case AT_STRING: return ::Unserialize(buffer, *static_cast<CUtlString*>(m_pData));
    case AT_VOID: return ::Unserialize(buffer, *static_cast<CUtlBinaryBlock*>(m_pData));
    case AT_TIME: return ::Unserialize(buffer, *static_cast<DmeTime_t*>(m_pData));
    case AT_COLOR: return ::Unserialize(buffer, *static_cast<Color*>(m_pData));
    case AT_VECTOR2: return ::Unserialize(buffer, *static_cast<Vector2D*>(m_pData));
    case AT_VECTOR3: return ::Unserialize(buffer, *static_cast<Vector*>(m_pData));
    case AT_VECTOR4: return ::Unserialize(buffer, *static_cast<Vector4D*>(m_pData));
    case AT_QANGLE: return ::Unserialize(buffer, *static_cast<QAngle*>(m_pData));
    case AT_QUATERNION: return ::Unserialize(buffer, *static_cast<Quaternion*>(m_pData));
    case AT_VMATRIX: return ::Unserialize(buffer, *static_cast<VMatrix*>(m_pData));
    case AT_INT_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<int>*>(m_pData));
    case AT_FLOAT_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<float>*>(m_pData));
    case AT_BOOL_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<bool>*>(m_pData));
    case AT_STRING_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<CUtlString>*>(m_pData));
    case AT_VOID_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<CUtlBinaryBlock>*>(m_pData));
    case AT_TIME_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<DmeTime_t>*>(m_pData));
    case AT_COLOR_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<Color>*>(m_pData));
    case AT_VECTOR2_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<Vector2D>*>(m_pData));
    case AT_VECTOR3_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<Vector>*>(m_pData));
    case AT_VECTOR4_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<Vector4D>*>(m_pData));
    case AT_QANGLE_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<QAngle>*>(m_pData));
    case AT_QUATERNION_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<Quaternion>*>(m_pData));
    case AT_VMATRIX_ARRAY: return ::Unserialize(buffer, *static_cast<CUtlVector<VMatrix>*>(m_pData));
    default: return false;
    }
}

namespace {
template<class T> bool ReadArrayElement(CUtlBuffer &buffer, CUtlVector<T> &values) {
    T value;
    if (!::Unserialize(buffer, value)) return false;
    values.AddToTail(value);
    return true;
}
}
bool CDmxAttribute::SerializeElement(int index, CUtlBuffer &buffer) const {
    if (index < 0 || index >= GetArrayCount()) return false;
    switch (m_Type) {
    case AT_INT_ARRAY: return ::Serialize(buffer, GetArray<int>()[index]);
    case AT_FLOAT_ARRAY: return ::Serialize(buffer, GetArray<float>()[index]);
    case AT_BOOL_ARRAY: return ::Serialize(buffer, GetArray<bool>()[index]);
    case AT_STRING_ARRAY: return ::Serialize(buffer, GetArray<CUtlString>()[index]);
    case AT_VOID_ARRAY: return ::Serialize(buffer, GetArray<CUtlBinaryBlock>()[index]);
    case AT_TIME_ARRAY: return ::Serialize(buffer, GetArray<DmeTime_t>()[index]);
    case AT_COLOR_ARRAY: return ::Serialize(buffer, GetArray<Color>()[index]);
    case AT_VECTOR2_ARRAY: return ::Serialize(buffer, GetArray<Vector2D>()[index]);
    case AT_VECTOR3_ARRAY: return ::Serialize(buffer, GetArray<Vector>()[index]);
    case AT_VECTOR4_ARRAY: return ::Serialize(buffer, GetArray<Vector4D>()[index]);
    case AT_QANGLE_ARRAY: return ::Serialize(buffer, GetArray<QAngle>()[index]);
    case AT_QUATERNION_ARRAY: return ::Serialize(buffer, GetArray<Quaternion>()[index]);
    case AT_VMATRIX_ARRAY: return ::Serialize(buffer, GetArray<VMatrix>()[index]);
    default: return false;
    }
}
bool CDmxAttribute::UnserializeElement(DmAttributeType_t type, CUtlBuffer &buffer) {
    if (!IsArrayType(type)) return false;
    if (m_Type != type) AllocateDataMemory_AndConstruct(type);
    switch (type) {
    case AT_INT_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<int>*>(m_pData));
    case AT_FLOAT_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<float>*>(m_pData));
    case AT_BOOL_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<bool>*>(m_pData));
    case AT_STRING_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<CUtlString>*>(m_pData));
    case AT_VOID_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<CUtlBinaryBlock>*>(m_pData));
    case AT_TIME_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<DmeTime_t>*>(m_pData));
    case AT_COLOR_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<Color>*>(m_pData));
    case AT_VECTOR2_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<Vector2D>*>(m_pData));
    case AT_VECTOR3_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<Vector>*>(m_pData));
    case AT_VECTOR4_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<Vector4D>*>(m_pData));
    case AT_QANGLE_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<QAngle>*>(m_pData));
    case AT_QUATERNION_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<Quaternion>*>(m_pData));
    case AT_VMATRIX_ARRAY: return ReadArrayElement(buffer, *static_cast<CUtlVector<VMatrix>*>(m_pData));
    default: return false;
    }
}

void CDmxAttribute::SetValueFromString(const char *text) {
    if (m_Type == AT_UNKNOWN) return;
    if (m_Type == AT_STRING) { SetValue(text); return; }
    if (!text || !*text) { SetToDefaultValue(); return; }
    CUtlBuffer buffer(text, V_strlen(text), CUtlBuffer::TEXT_BUFFER | CUtlBuffer::READ_ONLY);
    if (!Unserialize(m_Type, buffer)) SetToDefaultValue();
}
const char *CDmxAttribute::GetValueAsString(char *text, size_t capacity) const {
    CUtlBuffer buffer(text, static_cast<int>(capacity), CUtlBuffer::TEXT_BUFFER);
    Serialize(buffer);
    return text;
}
bool CDmxAttribute::SerializesOnMultipleLines() const {
    return m_Type == AT_VOID || m_Type == AT_VMATRIX;
}
