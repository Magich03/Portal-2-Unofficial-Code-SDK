#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstring>
namespace NativeDMX {
class Record {
    DECLARE_DMXELEMENT_UNPACK_NAMESPACE(NativeDMX)
private:
    int count;
    float weights[3];
    char name[12];
public:
    int CountOffset() const { return int(reinterpret_cast<const char*>(&count)-reinterpret_cast<const char*>(this)); }
    int WeightsOffset() const { return int(reinterpret_cast<const char*>(weights)-reinterpret_cast<const char*>(this)); }
    int NameOffset() const { return int(name-reinterpret_cast<const char*>(this)); }
};
}
BEGIN_DMXELEMENT_UNPACK_NAMESPACE(NativeDMX, Record)
    DMXELEMENT_UNPACK_FIELD("count", "7", int, count)
    DMXELEMENT_UNPACK_FIELD_ARRAY("weights", "0.5", float, weights)
    DMXELEMENT_UNPACK_FIELD_STRING("name", "unnamed", name)
END_DMXELEMENT_UNPACK_NAMESPACE(NativeDMX, Record, s_pUnpackParams)
struct PlainRecord { int value; float samples[2]; };
BEGIN_DMXELEMENT_UNPACK(PlainRecord)
    DMXELEMENT_UNPACK_FIELD("value", "3", int, value)
    DMXELEMENT_UNPACK_FIELD_ARRAY("samples", "0", float, samples)
END_DMXELEMENT_UNPACK(PlainRecord, plainFields)
#define CHECK(x) do { if(!(x)) { printf("Failure line %d\n",__LINE__);return 1; } } while(0)
int main() {
    NativeDMX::Record record;
    const auto *fields=record.GetUnpackStructure();
    CHECK(!strcmp(fields[0].m_pAttributeName,"count") && !strcmp(fields[0].m_pDefaultString,"7"));
    CHECK(fields[0].m_AttributeType==AT_INT && fields[0].m_nOffset==record.CountOffset() && fields[0].m_nSize==sizeof(int));
    CHECK(fields[1].m_AttributeType==AT_FLOAT_ARRAY && fields[1].m_nOffset==record.WeightsOffset());
    CHECK(fields[1].m_nSize==sizeof(float) && fields[1].m_nArrayLength==3);
    CHECK(fields[2].m_AttributeType==AT_STRING && fields[2].m_nOffset==record.NameOffset() && fields[2].m_nSize==12);
    for(int i=0;i<3;++i) CHECK(fields[i].m_nBitOffset==NO_BIT_OFFSET && fields[i].m_BitfieldType==NOT_A_BITFIELD && !fields[i].m_pSub);
    CHECK(!fields[3].m_pAttributeName && fields[3].m_AttributeType==AT_UNKNOWN);
    const auto *plain=DmxElementUnpackInit(static_cast<PlainRecord*>(nullptr));
    CHECK(plain[0].m_nOffset==offsetof(PlainRecord,value) && plain[0].m_AttributeType==AT_INT);
    CHECK(plain[1].m_nOffset==offsetof(PlainRecord,samples) && plain[1].m_nArrayLength==2 && plain[1].m_AttributeType==AT_FLOAT_ARRAY);
    CHECK(!plain[2].m_pAttributeName);
    puts("Native DMX declaration macros: namespace/private fields, scalar/array/string offsets, metadata and terminators passed.");
}

