#include "dmxfile_internal.h"
#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <cstring>
#include <climits>

bool WriteDMXBinary5(CUtlBuffer &buffer,CDmxElement *root) {
    if(buffer.IsText()||!buffer.IsValid())return false;
    std::vector<CDmxElement*> elements;
    std::unordered_map<CDmxElement*,int> indices;
    auto addElement=[&](CDmxElement *element) {
        if(element && indices.find(element)==indices.end()) {
            indices.emplace(element,int(elements.size()));elements.push_back(element);
        }
    };
    addElement(root);
    // Iterative traversal avoids recursion depth limits and visits shared nodes once.
    for(size_t i=0;i<elements.size();++i) {
        CDmxElement *element=elements[i];
        for(int j=0;j<element->AttributeCount();++j) {
            const CDmxAttribute *a=element->GetAttribute(j);
            if(!a)return false;
            if(a->GetType()==AT_ELEMENT)addElement(a->GetValue<CDmxElement*>());
            else if(a->GetType()==AT_ELEMENT_ARRAY) {
                const auto &links=a->GetArray<CDmxElement*>();
                for(int k=0;k<links.Count();++k)addElement(links[k]);
            }
        }
    }
    if(elements.size()>INT_MAX)return false;
    std::vector<std::string> symbols;
    std::unordered_map<std::string,int> dictionary;
    auto symbol=[&](const char *text) {
        auto found=dictionary.find(text);if(found!=dictionary.end())return found->second;
        int index=int(symbols.size());symbols.emplace_back(text);dictionary.emplace(text,index);return index;
    };
    for(auto *element:elements) {
        symbol(element->GetTypeString());symbol(element->GetName());
        for(int j=0;j<element->AttributeCount();++j) {
            const CDmxAttribute *a=element->GetAttribute(j);symbol(a->GetName());
            if(a->GetType()==AT_STRING)symbol(a->GetValueString());
        }
    }
    if(symbols.size()>INT_MAX)return false;
    CUtlBuffer encoded;
    encoded.PutString("<!-- dmx encoding binary 5 format dmx 1 -->\n");
    encoded.PutInt(int(symbols.size()));for(const auto &text:symbols)encoded.PutString(text.c_str());
    encoded.PutInt(int(elements.size()));
    for(auto *element:elements) {
        encoded.PutInt(dictionary.at(element->GetTypeString()));encoded.PutInt(dictionary.at(element->GetName()));
        encoded.Put(&element->GetId(),sizeof(UniqueId_t));
    }
    auto writeLink=[&](CDmxElement *element) {encoded.PutInt(element?indices.at(element):-1);};
    for(auto *element:elements) {
        int count=0;
        for(int j=0;j<element->AttributeCount();++j)
            if(strcmp(element->GetAttribute(j)->GetName(),"name"))++count;
        encoded.PutInt(count);
        for(int j=0;j<element->AttributeCount();++j) {
            const CDmxAttribute *a=element->GetAttribute(j);
            if(!strcmp(a->GetName(),"name"))continue;
            encoded.PutInt(dictionary.at(a->GetName()));encoded.PutChar(char(a->GetType()));
            switch(a->GetType()) {
            case AT_ELEMENT:writeLink(a->GetValue<CDmxElement*>());break;
            case AT_ELEMENT_ARRAY: {
                const auto &links=a->GetArray<CDmxElement*>();encoded.PutInt(links.Count());
                for(int k=0;k<links.Count();++k)writeLink(links[k]);break;
            }
            case AT_STRING:encoded.PutInt(dictionary.at(a->GetValueString()));break;
            default:if(!a->Serialize(encoded))return false;break;
            }
        }
    }
    if(!encoded.IsValid())return false;
    buffer.Put(encoded.Base(),encoded.TellPut());return buffer.IsValid();
}
