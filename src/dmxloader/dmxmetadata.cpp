// DMX storage types are distinct from datamodel handles (notably strings).
#include "dmxloader/dmxattribute.h"
const char *CDmxAttribute::s_pAttributeTypeName[AT_TYPE_COUNT] = {
    "unknown", "element", "int", "float", "bool", "string", "binary", "time",
    "color", "vector2", "vector3", "vector4", "qangle", "quaternion", "matrix",
    "element_array", "int_array", "float_array", "bool_array", "string_array",
    "binary_array", "time_array", "color_array", "vector2_array", "vector3_array",
    "vector4_array", "qangle_array", "quaternion_array", "matrix_array"
};
namespace {
const int sizes[AT_TYPE_COUNT] = {
    0, sizeof(CDmxElement*), sizeof(int), sizeof(float), sizeof(bool),
    sizeof(CUtlString), sizeof(CUtlBinaryBlock), sizeof(DmeTime_t), sizeof(Color),
    sizeof(Vector2D), sizeof(Vector), sizeof(Vector4D), sizeof(QAngle),
    sizeof(Quaternion), sizeof(VMatrix), sizeof(CUtlVector<CDmxElement*>),
    sizeof(CUtlVector<int>), sizeof(CUtlVector<float>), sizeof(CUtlVector<bool>),
    sizeof(CUtlVector<CUtlString>), sizeof(CUtlVector<CUtlBinaryBlock>),
    sizeof(CUtlVector<DmeTime_t>), sizeof(CUtlVector<Color>),
    sizeof(CUtlVector<Vector2D>), sizeof(CUtlVector<Vector>),
    sizeof(CUtlVector<Vector4D>), sizeof(CUtlVector<QAngle>),
    sizeof(CUtlVector<Quaternion>), sizeof(CUtlVector<VMatrix>)
};
}
int CDmxAttribute::AttributeDataSize(DmAttributeType_t type) {
    return type >= AT_UNKNOWN && type < AT_TYPE_COUNT ? sizes[type] : 0;
}
DmAttributeType_t CDmxAttribute::ArrayAttributeBasicType(DmAttributeType_t type) {
    return IsArrayType(type) ? static_cast<DmAttributeType_t>(type-AT_FIRST_ARRAY_TYPE+AT_FIRST_VALUE_TYPE) : type;
}
