// Defaults follow the Portal 2 public type traits, including identity rotation/matrix.
#include "dmxloader/dmxattribute.h"
void CDmxAttribute::SetToDefaultValue() {
    switch (m_Type) {
    case AT_ELEMENT: CDmAttributeInfo<CDmxElement*>::SetDefaultValue(*static_cast<CDmxElement**>(m_pData)); break;
    case AT_INT: CDmAttributeInfo<int>::SetDefaultValue(*static_cast<int*>(m_pData)); break;
    case AT_FLOAT: CDmAttributeInfo<float>::SetDefaultValue(*static_cast<float*>(m_pData)); break;
    case AT_BOOL: CDmAttributeInfo<bool>::SetDefaultValue(*static_cast<bool*>(m_pData)); break;
    case AT_STRING: CDmAttributeInfo<CUtlString>::SetDefaultValue(*static_cast<CUtlString*>(m_pData)); break;
    case AT_VOID: CDmAttributeInfo<CUtlBinaryBlock>::SetDefaultValue(*static_cast<CUtlBinaryBlock*>(m_pData)); break;
    case AT_TIME: CDmAttributeInfo<DmeTime_t>::SetDefaultValue(*static_cast<DmeTime_t*>(m_pData)); break;
    case AT_COLOR: CDmAttributeInfo<Color>::SetDefaultValue(*static_cast<Color*>(m_pData)); break;
    case AT_VECTOR2: CDmAttributeInfo<Vector2D>::SetDefaultValue(*static_cast<Vector2D*>(m_pData)); break;
    case AT_VECTOR3: CDmAttributeInfo<Vector>::SetDefaultValue(*static_cast<Vector*>(m_pData)); break;
    case AT_VECTOR4: CDmAttributeInfo<Vector4D>::SetDefaultValue(*static_cast<Vector4D*>(m_pData)); break;
    case AT_QANGLE: CDmAttributeInfo<QAngle>::SetDefaultValue(*static_cast<QAngle*>(m_pData)); break;
    case AT_QUATERNION: CDmAttributeInfo<Quaternion>::SetDefaultValue(*static_cast<Quaternion*>(m_pData)); break;
    case AT_VMATRIX: CDmAttributeInfo<VMatrix>::SetDefaultValue(*static_cast<VMatrix*>(m_pData)); break;
    case AT_ELEMENT_ARRAY: static_cast<CUtlVector<CDmxElement*>*>(m_pData)->RemoveAll(); break;
    case AT_INT_ARRAY: static_cast<CUtlVector<int>*>(m_pData)->RemoveAll(); break;
    case AT_FLOAT_ARRAY: static_cast<CUtlVector<float>*>(m_pData)->RemoveAll(); break;
    case AT_BOOL_ARRAY: static_cast<CUtlVector<bool>*>(m_pData)->RemoveAll(); break;
    case AT_STRING_ARRAY: static_cast<CUtlVector<CUtlString>*>(m_pData)->RemoveAll(); break;
    case AT_VOID_ARRAY: static_cast<CUtlVector<CUtlBinaryBlock>*>(m_pData)->RemoveAll(); break;
    case AT_TIME_ARRAY: static_cast<CUtlVector<DmeTime_t>*>(m_pData)->RemoveAll(); break;
    case AT_COLOR_ARRAY: static_cast<CUtlVector<Color>*>(m_pData)->RemoveAll(); break;
    case AT_VECTOR2_ARRAY: static_cast<CUtlVector<Vector2D>*>(m_pData)->RemoveAll(); break;
    case AT_VECTOR3_ARRAY: static_cast<CUtlVector<Vector>*>(m_pData)->RemoveAll(); break;
    case AT_VECTOR4_ARRAY: static_cast<CUtlVector<Vector4D>*>(m_pData)->RemoveAll(); break;
    case AT_QANGLE_ARRAY: static_cast<CUtlVector<QAngle>*>(m_pData)->RemoveAll(); break;
    case AT_QUATERNION_ARRAY: static_cast<CUtlVector<Quaternion>*>(m_pData)->RemoveAll(); break;
    case AT_VMATRIX_ARRAY: static_cast<CUtlVector<VMatrix>*>(m_pData)->RemoveAll(); break;
    default: break;
    }
}
