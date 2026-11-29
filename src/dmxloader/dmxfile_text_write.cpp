#include "dmxfile_internal.h"
#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <vector>
#include <unordered_set>
#include <string>
#include <algorithm>
#include <cstring>
namespace {
std::string Quote(const char *value) {
    std::string out="\"";
    for(const char *p=value;*p;++p) {
        switch(*p) {
        case '\\':out+="\\\\";break;case '"':out+="\\\"";break;
        case '\n':out+="\\n";break;case '\r':out+="\\r";break;case '\t':out+="\\t";break;
        default:out+=*p;break;
        }
    }
    return out+'"';
}
std::string Id(CDmxElement *element) {
    if(!element)return Quote("");
    char text[40];UniqueIdToString(element->GetId(),text,sizeof(text));return Quote(text);
}
}
bool WriteDMXKeyValues2(CUtlBuffer &buffer,CDmxElement *root) {
    if(!buffer.IsText()||!buffer.IsValid())return false;
    std::vector<CDmxElement*> elements;std::unordered_set<CDmxElement*> seen;
    auto add=[&](CDmxElement *e){if(e&&seen.insert(e).second)elements.push_back(e);};add(root);
    for(size_t i=0;i<elements.size();++i)for(int j=0;j<elements[i]->AttributeCount();++j) {
        const auto *a=elements[i]->GetAttribute(j);if(!a)return false;
        if(a->GetType()==AT_ELEMENT)add(a->GetValue<CDmxElement*>());
        if(a->GetType()==AT_ELEMENT_ARRAY) {
            const auto &links=a->GetArray<CDmxElement*>();for(int k=0;k<links.Count();++k)add(links[k]);
        }
    }
    std::string text="<!-- dmx encoding keyvalues2 1 format dmx 1 -->\n";
    for(auto *element:elements) {
        text+=Quote(element->GetTypeString())+"\n{\n\t\"id\" \"elementid\" "+Id(element)+"\n";
        std::vector<const CDmxAttribute*> attributes;
        for(int i=0;i<element->AttributeCount();++i)attributes.push_back(element->GetAttribute(i));
        std::sort(attributes.begin(),attributes.end(),[](const CDmxAttribute *a,const CDmxAttribute *b){return strcmp(a->GetName(),b->GetName())<0;});
        for(const auto *a:attributes) {
            if(a->GetType()<=AT_UNKNOWN||a->GetType()>=AT_TYPE_COUNT)return false;
            text+='\t'+Quote(a->GetName())+' '+Quote(a->GetTypeString())+' ';
            if(IsArrayType(a->GetType())) {
                text+="\n\t[\n";
                for(int i=0;i<a->GetArrayCount();++i) {
                    text+="\t\t";
                    if(a->GetType()==AT_ELEMENT_ARRAY)text+="\"element\" "+Id(a->GetArray<CDmxElement*>()[i]);
                    else if(a->GetType()==AT_STRING_ARRAY)text+=Quote(a->GetArray<CUtlString>()[i].String());
                    else {
                        CUtlBuffer value(0,0,CUtlBuffer::TEXT_BUFFER);
                        if(!a->SerializeElement(i,value))return false;
                        text+=Quote(static_cast<const char*>(value.Base()));
                    }
                    text+=(i+1<a->GetArrayCount())?",\n":"\n";
                }
                text+="\t]\n";
            } else {
                if(a->GetType()==AT_ELEMENT)text+=Id(a->GetValue<CDmxElement*>());
                else if(a->GetType()==AT_STRING)text+=Quote(a->GetValueString());
                else {
                    CUtlBuffer value(0,0,CUtlBuffer::TEXT_BUFFER);
                    if(!a->Serialize(value))return false;
                    text+=Quote(static_cast<const char*>(value.Base()));
                }
                text+='\n';
            }
        }
        text+="}\n\n";
    }
    buffer.Put(text.data(),int(text.size()));return buffer.IsValid();
}
