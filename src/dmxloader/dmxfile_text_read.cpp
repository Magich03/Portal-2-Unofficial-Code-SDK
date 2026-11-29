#include "dmxfile_internal.h"
#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <cstring>
#include <cctype>
namespace {
struct Token {std::string text;bool quoted=false;};
bool Lex(const char *data,size_t length,std::vector<Token> &tokens) {
    size_t p=0;
    while(p<length) {
        unsigned char ch=data[p];
        if(std::isspace(ch)){++p;continue;}
        if(ch=='/' && p+1<length && data[p+1]=='/') {while(p<length && data[p]!='\n')++p;continue;}
        if(ch=='"') {
            Token t;t.quoted=true;++p;bool closed=false;
            while(p<length) {
                char c=data[p++];if(c=='"'){closed=true;break;}
                if(c=='\\') {
                    if(p==length)return false;c=data[p++];
                    switch(c) {case 'n':c='\n';break;case 'r':c='\r';break;case 't':c='\t';break;
                    case '\\':case '"':break;default:return false;}
                }
                if(!c)return false;t.text+=c;
            }
            if(!closed)return false;tokens.push_back(t);continue;
        }
        if(ch=='{'||ch=='}'||ch=='['||ch==']'||ch==',') {tokens.push_back({std::string(1,char(ch)),false});++p;continue;}
        return false;
    }
    return true;
}
struct Value {std::string text;int embedded=-1;};
struct Attribute {std::string name;int type;std::vector<Value> values;};
struct Element {std::string type,id;std::vector<Attribute> attributes;};
struct Parser {
    const std::vector<Token> &tokens;size_t p=0;std::vector<Element> elements;
    bool Is(const char *text) const {return p<tokens.size()&&!tokens[p].quoted&&tokens[p].text==text;}
    bool Take(const char *text) {if(!Is(text))return false;++p;return true;}
    bool String(std::string &s){if(p==tokens.size()||!tokens[p].quoted)return false;s=tokens[p++].text;return true;}
    int Type(const std::string &s) {for(int i=1;i<AT_TYPE_COUNT;++i)if(s==CDmxAttribute::s_pAttributeTypeName[i])return i;return AT_UNKNOWN;}
    bool ElementBody(const std::string &type,int &index,int depth) {
        if(depth>256||!Take("{"))return false;
        index=int(elements.size());elements.push_back({type,"",{}});
        while(!Is("}")) {
            Attribute a;std::string typeName;
            if(!String(a.name)||!String(typeName))return false;
            if(a.name=="id" && typeName=="elementid") {
                if(!elements[index].id.empty()||!String(elements[index].id))return false;continue;
            }
            a.type=Type(typeName);
            if(Is("{")) {
                a.type=AT_ELEMENT;Value value;if(!ElementBody(typeName,value.embedded,depth+1))return false;a.values.push_back(value);
            } else if(IsArrayType(static_cast<DmAttributeType_t>(a.type))) {
                if(!Take("["))return false;
                while(!Is("]")) {
                    Value value;
                    if(a.type==AT_ELEMENT_ARRAY) {
                        std::string kind;if(!String(kind))return false;
                        if(kind=="element") {if(!String(value.text))return false;}
                        else if(!ElementBody(kind,value.embedded,depth+1))return false;
                    } else if(!String(value.text))return false;
                    a.values.push_back(value);
                    if(!Is("]")&&!Take(","))return false;
                }
                ++p;
            } else {
                if(a.type==AT_UNKNOWN)return false;
                Value value;if(!String(value.text))return false;a.values.push_back(value);
            }
            for(const auto &existing:elements[index].attributes)if(existing.name==a.name)return false;
            elements[index].attributes.push_back(a);
        }
        ++p;return true;
    }
};
}
class CDmxSerializerKeyValues2 {
public:
    static bool Read(CUtlBuffer &buffer,CDmxElement **root) {
        if(!root)return false;*root=nullptr;if(!buffer.IsText()||!buffer.IsValid()||buffer.GetBytesRemaining()<=0)return false;
        const char *data=static_cast<const char*>(buffer.Base())+buffer.TellGet();size_t length=buffer.GetBytesRemaining();
        int headerBytes;if(!ReadDMXHeaderSize(buffer,headerBytes))return false;
        std::vector<Token> tokens;if(!Lex(data+headerBytes,length-headerBytes,tokens))return false;
        Parser parser{tokens};
        while(parser.p<tokens.size()) {std::string type;int index;if(!parser.String(type)||!parser.ElementBody(type,index,0))return false;}
        std::vector<UniqueId_t> ids(parser.elements.size());std::unordered_map<std::string,int> dictionary;
        for(size_t i=0;i<parser.elements.size();++i) {
            const auto &id=parser.elements[i].id;if(id.empty())continue;
            if(id.size()!=36||!UniqueIdFromString(&ids[i],id.c_str()))return false;
            char canonical[40];UniqueIdToString(ids[i],canonical,sizeof(canonical));
            if(!dictionary.emplace(canonical,int(i)).second)return false;
        }
        auto resolve=[&](const Value &value,int &index) {
            index=value.embedded;if(index>=0)return true;
            if(value.text.empty())return true;UniqueId_t id;
            if(value.text.size()!=36||!UniqueIdFromString(&id,value.text.c_str()))return false;
            char canonical[40];UniqueIdToString(id,canonical,sizeof(canonical));auto it=dictionary.find(canonical);
            if(it==dictionary.end())return false;index=it->second;return true;
        };
        // Check references before allocating the graph, including forward references.
        for(const auto &e:parser.elements)for(const auto &a:e.attributes)
            if(a.type==AT_ELEMENT||a.type==AT_ELEMENT_ARRAY)for(const auto &v:a.values){int index;if(!resolve(v,index))return false;}
        std::vector<CDmxElement*> elements;
        auto fail=[&](){for(auto *e:elements)e->~CDmxElement();return false;};
        for(size_t i=0;i<parser.elements.size();++i) {
            auto *e=CreateDmxElement(parser.elements[i].type.c_str());if(!e)return fail();elements.push_back(e);
            if(!parser.elements[i].id.empty())e->SetId(ids[i]);
        }
        for(size_t i=0;i<elements.size();++i)for(const auto &a:parser.elements[i].attributes) {
            auto *attribute=elements[i]->AddAttribute(a.name.c_str());if(!attribute)return fail();
            if(a.type==AT_ELEMENT||a.type==AT_ELEMENT_ARRAY) {
                if(a.type==AT_ELEMENT_ARRAY)attribute->GetArrayForEdit<CDmxElement*>();
                for(const auto &v:a.values) {
                    int index;resolve(v,index);auto *link=index<0?nullptr:elements[index];
                    if(a.type==AT_ELEMENT)attribute->SetValue(link);else attribute->GetArrayForEdit<CDmxElement*>().AddToTail(link);
                }
            } else if(a.type==AT_STRING)attribute->SetValue(a.values[0].text.c_str());
            else if(a.type==AT_STRING_ARRAY) {
                auto &array=attribute->GetArrayForEdit<CUtlString>();for(const auto &v:a.values)array.AddToTail(CUtlString(v.text.c_str()));
            } else if(IsArrayType(static_cast<DmAttributeType_t>(a.type))) {
                // Initialize even empty arrays without inventing a value token.
                if(a.values.empty()) {int zero=0;CUtlBuffer empty(&zero,4,CUtlBuffer::READ_ONLY);if(!attribute->Unserialize(static_cast<DmAttributeType_t>(a.type),empty))return fail();}
                for(const auto &v:a.values) {CUtlBuffer value(v.text.data(),int(v.text.size()),CUtlBuffer::TEXT_BUFFER|CUtlBuffer::READ_ONLY);
                    if(!attribute->UnserializeElement(static_cast<DmAttributeType_t>(a.type),value))return fail();}
            } else {
                const auto &v=a.values[0];CUtlBuffer value(v.text.data(),int(v.text.size()),CUtlBuffer::TEXT_BUFFER|CUtlBuffer::READ_ONLY);
                if(!attribute->Unserialize(static_cast<DmAttributeType_t>(a.type),value))return fail();
            }
        }
        buffer.SeekGet(CUtlBuffer::SEEK_CURRENT,int(length));if(!elements.empty())*root=elements[0];return true;
    }
};
bool ReadDMXKeyValues2(CUtlBuffer &buffer,CDmxElement **root){return CDmxSerializerKeyValues2::Read(buffer,root);}
