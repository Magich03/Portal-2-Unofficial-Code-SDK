// Copy values through their types: owning buffers must never be memcpy aliases.
#include "dmxloader/dmxattribute.h"
void CDmxAttribute::SetValue(const CDmxAttribute *source) {
    if (!source || source == this) return;
    switch (source->GetType()) {
    case AT_ELEMENT: SetValue<CDmxElement*>(source->GetValue<CDmxElement*>()); break;
    case AT_INT: SetValue<int>(source->GetValue<int>()); break;
    case AT_FLOAT: SetValue<float>(source->GetValue<float>()); break;
    case AT_BOOL: SetValue<bool>(source->GetValue<bool>()); break;
    case AT_STRING: SetValue<CUtlString>(source->GetValue<CUtlString>()); break;
    case AT_VOID: SetValue<CUtlBinaryBlock>(source->GetValue<CUtlBinaryBlock>()); break;
    case AT_TIME: SetValue<DmeTime_t>(source->GetValue<DmeTime_t>()); break;
    case AT_COLOR: SetValue<Color>(source->GetValue<Color>()); break;
    case AT_VECTOR2: SetValue<Vector2D>(source->GetValue<Vector2D>()); break;
    case AT_VECTOR3: SetValue<Vector>(source->GetValue<Vector>()); break;
    case AT_VECTOR4: SetValue<Vector4D>(source->GetValue<Vector4D>()); break;
    case AT_QANGLE: SetValue<QAngle>(source->GetValue<QAngle>()); break;
    case AT_QUATERNION: SetValue<Quaternion>(source->GetValue<Quaternion>()); break;
    case AT_VMATRIX: SetValue<VMatrix>(source->GetValue<VMatrix>()); break;
    case AT_ELEMENT_ARRAY: GetArrayForEdit<CDmxElement*>() = source->GetArray<CDmxElement*>(); break;
    case AT_INT_ARRAY: GetArrayForEdit<int>() = source->GetArray<int>(); break;
    case AT_FLOAT_ARRAY: GetArrayForEdit<float>() = source->GetArray<float>(); break;
    case AT_BOOL_ARRAY: GetArrayForEdit<bool>() = source->GetArray<bool>(); break;
    case AT_STRING_ARRAY: GetArrayForEdit<CUtlString>() = source->GetArray<CUtlString>(); break;
    case AT_VOID_ARRAY: GetArrayForEdit<CUtlBinaryBlock>() = source->GetArray<CUtlBinaryBlock>(); break;
    case AT_TIME_ARRAY: GetArrayForEdit<DmeTime_t>() = source->GetArray<DmeTime_t>(); break;
    case AT_COLOR_ARRAY: GetArrayForEdit<Color>() = source->GetArray<Color>(); break;
    case AT_VECTOR2_ARRAY: GetArrayForEdit<Vector2D>() = source->GetArray<Vector2D>(); break;
    case AT_VECTOR3_ARRAY: GetArrayForEdit<Vector>() = source->GetArray<Vector>(); break;
    case AT_VECTOR4_ARRAY: GetArrayForEdit<Vector4D>() = source->GetArray<Vector4D>(); break;
    case AT_QANGLE_ARRAY: GetArrayForEdit<QAngle>() = source->GetArray<QAngle>(); break;
    case AT_QUATERNION_ARRAY: GetArrayForEdit<Quaternion>() = source->GetArray<Quaternion>(); break;
    case AT_VMATRIX_ARRAY: GetArrayForEdit<VMatrix>() = source->GetArray<VMatrix>(); break;
    case AT_UNKNOWN: FreeDataMemory(); break;
    default: break;
    }
}
