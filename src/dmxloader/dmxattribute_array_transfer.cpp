#include "dmxloader/dmxattribute.h"
#include <cstring>

void CDmxAttribute::SetArrayCount(int count) {
    if(count<0 || !m_pData)return;
    switch(m_Type) {
    case AT_ELEMENT_ARRAY: static_cast<CUtlVector<CDmxElement*>*>(m_pData)->SetCount(count); break;
    case AT_INT_ARRAY: static_cast<CUtlVector<int>*>(m_pData)->SetCount(count); break;
    case AT_FLOAT_ARRAY: static_cast<CUtlVector<float>*>(m_pData)->SetCount(count); break;
    case AT_BOOL_ARRAY: static_cast<CUtlVector<bool>*>(m_pData)->SetCount(count); break;
    case AT_STRING_ARRAY: static_cast<CUtlVector<CUtlString>*>(m_pData)->SetCount(count); break;
    case AT_VOID_ARRAY: static_cast<CUtlVector<CUtlBinaryBlock>*>(m_pData)->SetCount(count); break;
    case AT_TIME_ARRAY: static_cast<CUtlVector<DmeTime_t>*>(m_pData)->SetCount(count); break;
    case AT_COLOR_ARRAY: static_cast<CUtlVector<Color>*>(m_pData)->SetCount(count); break;
    case AT_VECTOR2_ARRAY: static_cast<CUtlVector<Vector2D>*>(m_pData)->SetCount(count); break;
    case AT_VECTOR3_ARRAY: static_cast<CUtlVector<Vector>*>(m_pData)->SetCount(count); break;
    case AT_VECTOR4_ARRAY: static_cast<CUtlVector<Vector4D>*>(m_pData)->SetCount(count); break;
    case AT_QANGLE_ARRAY: static_cast<CUtlVector<QAngle>*>(m_pData)->SetCount(count); break;
    case AT_QUATERNION_ARRAY: static_cast<CUtlVector<Quaternion>*>(m_pData)->SetCount(count); break;
    case AT_VMATRIX_ARRAY: static_cast<CUtlVector<VMatrix>*>(m_pData)->SetCount(count); break;
    default: break;
    }
}
const void *CDmxAttribute::GetArrayBase() const {
    if(!m_pData)return nullptr;
    switch(m_Type) {
    case AT_ELEMENT_ARRAY: return static_cast<const CUtlVector<CDmxElement*>*>(m_pData)->Base();
    case AT_INT_ARRAY: return static_cast<const CUtlVector<int>*>(m_pData)->Base();
    case AT_FLOAT_ARRAY: return static_cast<const CUtlVector<float>*>(m_pData)->Base();
    case AT_BOOL_ARRAY: return static_cast<const CUtlVector<bool>*>(m_pData)->Base();
    case AT_STRING_ARRAY: return static_cast<const CUtlVector<CUtlString>*>(m_pData)->Base();
    case AT_VOID_ARRAY: return static_cast<const CUtlVector<CUtlBinaryBlock>*>(m_pData)->Base();
    case AT_TIME_ARRAY: return static_cast<const CUtlVector<DmeTime_t>*>(m_pData)->Base();
    case AT_COLOR_ARRAY: return static_cast<const CUtlVector<Color>*>(m_pData)->Base();
    case AT_VECTOR2_ARRAY: return static_cast<const CUtlVector<Vector2D>*>(m_pData)->Base();
    case AT_VECTOR3_ARRAY: return static_cast<const CUtlVector<Vector>*>(m_pData)->Base();
    case AT_VECTOR4_ARRAY: return static_cast<const CUtlVector<Vector4D>*>(m_pData)->Base();
    case AT_QANGLE_ARRAY: return static_cast<const CUtlVector<QAngle>*>(m_pData)->Base();
    case AT_QUATERNION_ARRAY: return static_cast<const CUtlVector<Quaternion>*>(m_pData)->Base();
    case AT_VMATRIX_ARRAY: return static_cast<const CUtlVector<VMatrix>*>(m_pData)->Base();
    default: return nullptr;
    }
}

void CDmxAttribute::SetArrayValue(DmAttributeType_t type, const void *source,
    int dataSize, int count, int stride) {
    // Structure transfer supports non-owning value arrays. Strings and binary
    // blocks require their typed owning setters, not byte copies.
    if(!IsArrayType(type) || type==AT_STRING_ARRAY || type==AT_VOID_ARRAY ||
       type==AT_ELEMENT_ARRAY || count<0 || dataSize<0 || stride<0 || (!source && count))return;
    const int size=AttributeDataSize(ArrayAttributeBasicType(type));
    if(size<=0)return;
    if(m_Type!=type)AllocateDataMemory_AndConstruct(type);
    if(!m_pData)return;
    SetArrayCount(count);
    unsigned char *destination=static_cast<unsigned char*>(const_cast<void*>(GetArrayBase()));
    const unsigned char *input=static_cast<const unsigned char*>(source);
    const int copied=dataSize<size?dataSize:size;
    for(int i=0;i<count;++i) {
        if(copied<size)memset(destination,0,size);
        if(copied)memcpy(destination,input,copied);
        destination+=size;input+=stride;
    }
}

void CDmxAttribute::GetArrayValue(DmAttributeType_t type, void *destination,
    int dataSize, int count, const char *defaultString) const {
    if(type!=m_Type || !IsArrayType(type) || type==AT_STRING_ARRAY ||
       type==AT_VOID_ARRAY || type==AT_ELEMENT_ARRAY || !destination || dataSize<=0 || count<=0)return;
    const DmAttributeType_t basic=ArrayAttributeBasicType(type);
    const int size=AttributeDataSize(basic);
    const int copied=dataSize<size?dataSize:size;
    if(copied<=0)return;
    const int available=GetArrayCount();
    const int used=available<count?available:count;
    auto *output=static_cast<unsigned char*>(destination);
    const auto *input=static_cast<const unsigned char*>(GetArrayBase());
    if(used && !input)return;
    // The native helper packs the clamped element width, even when dataSize
    // exceeds native width. Bound copies by the caller's destination count.
    for(int i=0;i<used;++i)memcpy(output+size_t(i)*copied,input+size_t(i)*size,copied);
    if(used<count && defaultString) {
        CDmxAttribute fallback(static_cast<const char*>(nullptr));
        fallback.AllocateDataMemory_AndConstruct(basic);
        fallback.SetValueFromString(defaultString);
        if(!fallback.m_pData)return;
        for(int i=used;i<count;++i)memcpy(output+size_t(i)*copied,fallback.m_pData,copied);
    }
}

void CDmxAttribute::SetValue(DmAttributeType_t type, const void *source, int length) {
    // Owning strings/binary blocks and vectors use their typed setters.
    if(type<=AT_UNKNOWN || type>=AT_FIRST_ARRAY_TYPE || type==AT_STRING ||
       type==AT_VOID || length<0 || (!source && length))return;
    const int size=AttributeDataSize(type);
    if(size<=0)return;
    const int copied=length<size?length:size;
    // Snapshot before replacing storage, including a source aliased to this value.
    unsigned char value[sizeof(VMatrix)];
    if(size>int(sizeof(value)))return;
    if(copied)memcpy(value,source,copied);
    if(m_Type!=type) {
        AllocateDataMemory_AndConstruct(type);
        if(!m_pData)return;
        // Partial first assignments must not expose uninitialized high bytes.
        memset(m_pData,0,size);
    }
    if(m_pData && copied)memcpy(m_pData,value,copied);
}
