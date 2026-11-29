#include "dmxloader/dmxelement.h"
#include "tier1/strtools.h"
#include <cstring>
#include <vector>
#include <string>
namespace {
int BitStorage(BitfieldType_t type) {
    switch(type) {
    case BITFIELD_TYPE_BOOL: case BITFIELD_TYPE_CHAR: case BITFIELD_TYPE_UNSIGNED_CHAR:return 1;
    case BITFIELD_TYPE_SHORT: case BITFIELD_TYPE_UNSIGNED_SHORT:return 2;
    case BITFIELD_TYPE_INT: case BITFIELD_TYPE_UNSIGNED_INT:return 4;
    default:return 0;
    }
}
bool BitMask(const DmxElementUnpackStructure_t &field,unsigned &mask,int &bytes) {
    bytes=BitStorage(field.m_BitfieldType);
    if(!bytes || field.m_nBitOffset<0 || field.m_nSize<=0 || field.m_nSize>bytes*8-field.m_nBitOffset)return false;
    mask=field.m_nSize==32?~0u:(1u<<field.m_nSize)-1;
    return true;
}
bool Supported(const DmxElementUnpackStructure_t &field) {
    auto type=field.m_AttributeType;
    return type>AT_UNKNOWN && type<AT_TYPE_COUNT && type!=AT_VOID && type!=AT_VOID_ARRAY &&
        type!=AT_STRING_ARRAY && (!IsArrayType(type)||field.m_nBitOffset==NO_BIT_OFFSET);
}
}
void CDmxElement::UnpackIntoStructure(void *data,const DmxElementUnpackStructure_t *fields) const {
    if(!data||!fields)return;
    for(auto *f=fields;f->m_AttributeType!=AT_UNKNOWN;++f) {
        if(f->m_nOffset<0)continue;
        auto *destination=static_cast<unsigned char*>(data)+f->m_nOffset;
        if(f->m_pSub) {UnpackIntoStructure(destination,f->m_pSub);continue;}
        if(!Supported(*f))continue;
        CDmxAttribute fallback(static_cast<const char*>(nullptr));
        const CDmxAttribute *attribute=GetAttribute(f->m_pAttributeName);
        if(!attribute) {
            if(!f->m_pDefaultString)continue;
            fallback.AllocateDataMemory_AndConstruct(f->m_AttributeType);
            if(!IsArrayType(f->m_AttributeType))fallback.SetValueFromString(f->m_pDefaultString);
            attribute=&fallback;
        }
        if(attribute->GetType()!=f->m_AttributeType)continue;
        if(f->m_AttributeType==AT_STRING) {
            if(f->m_nSize==UTL_STRING_SIZE)*reinterpret_cast<CUtlString*>(destination)=attribute->GetValueString();
            else if(f->m_nSize>0)V_strncpy(reinterpret_cast<char*>(destination),attribute->GetValueString(),f->m_nSize);
            continue;
        }
        if(CDmxAttribute::ArrayAttributeBasicType(f->m_AttributeType)==AT_FLOAT && f->m_nSize==16) {
            const int count=IsArrayType(f->m_AttributeType)?f->m_nArrayLength:1;
            if(count<=0)continue;
            std::vector<float> values(count,0);
            if(IsArrayType(f->m_AttributeType))attribute->GetArrayValue(f->m_AttributeType,values.data(),4,count,f->m_pDefaultString);
            else values[0]=attribute->GetValue<float>();
            for(int i=0;i<count;++i)for(int lane=0;lane<4;++lane)memcpy(destination+i*16+lane*4,&values[i],4);
        } else if(IsArrayType(f->m_AttributeType)) {
            attribute->GetArrayValue(f->m_AttributeType,destination,f->m_nSize,f->m_nArrayLength,f->m_pDefaultString);
        } else if(f->m_nBitOffset!=NO_BIT_OFFSET) {
            unsigned mask;int bytes;
            if(f->m_AttributeType!=AT_INT || !BitMask(*f,mask,bytes))continue;
            unsigned prior=0;memcpy(&prior,destination,bytes);
            unsigned shifted=mask<<f->m_nBitOffset;
            unsigned value=(prior&~shifted)|((unsigned(attribute->GetValue<int>())&mask)<<f->m_nBitOffset);
            memcpy(destination,&value,bytes);
        } else if(f->m_nSize>0) {
            const int size=CDmxAttribute::AttributeDataSize(f->m_AttributeType);
            memcpy(destination,attribute->m_pData,f->m_nSize<size?f->m_nSize:size);
        }
    }
}
void CDmxElement::AddAttributesFromStructure(const void *data,const DmxElementUnpackStructure_t *fields) {
    if(!data||!fields)return;
    for(auto *f=fields;f->m_AttributeType!=AT_UNKNOWN;++f) {
        if(f->m_nOffset<0)continue;
        const auto *source=static_cast<const unsigned char*>(data)+f->m_nOffset;
        if(f->m_pSub) {
            auto *child=CreateDmxElement(f->m_pTypeName);if(!child)return;
            child->AddAttributesFromStructure(source,f->m_pSub);SetValue(f->m_pAttributeName,child);continue;
        }
        if(!Supported(*f)||HasAttribute(f->m_pAttributeName))continue;
        auto *attribute=AddAttribute(f->m_pAttributeName);if(!attribute)return;
        if(f->m_AttributeType==AT_STRING) {
            if(f->m_nSize==UTL_STRING_SIZE)attribute->SetValue(reinterpret_cast<const CUtlString*>(source)->String());
            else if(f->m_nSize>0) {
                int length=0;while(length<f->m_nSize && source[length])++length;
                std::string value(reinterpret_cast<const char*>(source),length);attribute->SetValue(value.c_str());
            }
            continue;
        }
        int size=f->m_nSize;
        if(CDmxAttribute::ArrayAttributeBasicType(f->m_AttributeType)==AT_FLOAT && size==16)size=4;
        if(IsArrayType(f->m_AttributeType))attribute->SetArrayValue(f->m_AttributeType,source,size,f->m_nArrayLength,f->m_nSize);
        else if(f->m_nBitOffset!=NO_BIT_OFFSET) {
            unsigned mask;int bytes;
            if(f->m_AttributeType!=AT_INT || !BitMask(*f,mask,bytes))continue;
            unsigned raw=0;memcpy(&raw,source,bytes);raw=(raw>>f->m_nBitOffset)&mask;
            bool signedField=f->m_BitfieldType==BITFIELD_TYPE_CHAR || f->m_BitfieldType==BITFIELD_TYPE_SHORT || f->m_BitfieldType==BITFIELD_TYPE_INT;
            if(signedField && f->m_nSize<32 && (raw&(1u<<(f->m_nSize-1))))raw|=~mask;
            int value=static_cast<int>(raw);attribute->SetValue(value);
        } else attribute->SetValue(f->m_AttributeType,source,size);
    }
}
