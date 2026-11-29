#include "dmxfile_internal.h"
#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <vector>
#include <string>
#include <cstring>

namespace {
struct Cursor {
    const unsigned char *data; size_t size, pos=0; int version=5;
    bool Skip(size_t count) { if(count>size-pos)return false;pos+=count;return true; }
    bool Int(int &value) {
        if(size-pos<4)return false;
        unsigned v=unsigned(data[pos])|(unsigned(data[pos+1])<<8)|(unsigned(data[pos+2])<<16)|(unsigned(data[pos+3])<<24);
        value=static_cast<int>(v);pos+=4;return true;
    }
    bool Short(int &value) {
        if(size-pos<2)return false;
        value=int(static_cast<short>(unsigned(data[pos])|(unsigned(data[pos+1])<<8)));pos+=2;return true;
    }
    bool String(std::string &value) {
        size_t start=pos;while(pos<size && data[pos])++pos;
        if(pos==size)return false;
        value.assign(reinterpret_cast<const char*>(data+start),pos-start);++pos;return true;
    }
};
struct Attribute { int name,type;size_t start,end; };
struct Element { int type;std::string name;UniqueId_t id;std::vector<Attribute> attributes; };
bool Symbol(Cursor &c,int &index,size_t count) {return (c.version>=5?c.Int(index):c.Short(index))&&index>=0&&size_t(index)<count;}
bool Link(Cursor &c,int &index,size_t count) {
    if(!c.Int(index))return false;
    if(index==-2) {std::string external;return c.String(external);}
    return index==-1 || (index>=0&&size_t(index)<count);
}
bool Value(Cursor &c,int type,size_t symbols,size_t elements,bool arrayValue=false) {
    if(type>=AT_FIRST_ARRAY_TYPE && type<AT_TYPE_COUNT) {
        int count;if(!c.Int(count)||count<0||size_t(count)>c.size-c.pos)return false;
        int basic=type-AT_FIRST_ARRAY_TYPE+AT_FIRST_VALUE_TYPE;
        for(int i=0;i<count;++i)if(!Value(c,basic,symbols,elements,true))return false;
        return true;
    }
    int value;
    switch(type) {
    case AT_ELEMENT:return Link(c,value,elements);
    case AT_STRING:
        if(arrayValue || c.version<4) {std::string text;return c.String(text);}
        return Symbol(c,value,symbols);
    case AT_VOID:return c.Int(value)&&value>=0&&c.Skip(size_t(value));
    case AT_INT:case AT_FLOAT:case AT_TIME:case AT_COLOR:return c.Skip(4);
    case AT_BOOL:return c.Skip(1);
    case AT_VECTOR2:return c.Skip(8);
    case AT_VECTOR3:case AT_QANGLE:return c.Skip(12);
    case AT_VECTOR4:case AT_QUATERNION:return c.Skip(16);
    case AT_VMATRIX:return c.Skip(64);
    default:return false;
    }
}
}
// This is the native friend declared in dmxelement.h, not an ABI adapter.
class CDmxSerializer {
public:
    static bool Read(CUtlBuffer &buffer,CDmxElement **root) {
        if(!root)return false;*root=nullptr;
        if(buffer.IsText()||!buffer.IsValid()||buffer.GetBytesRemaining()<=0)return false;
        Cursor c{static_cast<const unsigned char*>(buffer.Base())+buffer.TellGet(),size_t(buffer.GetBytesRemaining())};
        int headerBytes;
        if(!ReadDMXHeaderSize(buffer,headerBytes,&c.version))return false;
        c.pos=size_t(headerBytes);
        int count;if(!(c.version>=4?c.Int(count):c.Short(count))||count<0||size_t(count)>c.size-c.pos)return false;
        std::vector<std::string> symbols;
        for(int i=0;i<count;++i) {std::string symbol;if(!c.String(symbol))return false;symbols.push_back(symbol);}
        if(!c.Int(count)||count<0||size_t(count)>(c.size-c.pos)/(c.version<4?19:c.version<5?20:24))return false;
        std::vector<Element> descriptions(size_t(count),Element{});
        for(auto &e:descriptions) {
            if(!Symbol(c,e.type,symbols.size()))return false;
            if(c.version>=4) {int name;if(!Symbol(c,name,symbols.size()))return false;e.name=symbols[name];}
            else if(!c.String(e.name))return false;
            if(c.size-c.pos<16)return false;
            memcpy(&e.id,c.data+c.pos,16);c.pos+=16;
        }
        for(auto &e:descriptions) {
            int attributes;if(!c.Int(attributes)||attributes<0||size_t(attributes)>(c.size-c.pos)/(c.version>=5?5:3))return false;
            for(int i=0;i<attributes;++i) {
                Attribute a;if(!Symbol(c,a.name,symbols.size())||c.pos==c.size)return false;
                a.type=c.data[c.pos++];a.start=c.pos;
                if(!Value(c,a.type,symbols.size(),descriptions.size()))return false;
                a.end=c.pos;e.attributes.push_back(a);
            }
        }
        // Validate the entire payload before allocating elements or variable arrays.
        std::vector<CDmxElement*> elements;
        for(const auto &e:descriptions) {
            CDmxElement *element=CreateDmxElement(symbols[e.type].c_str());
            if(!element) {for(auto *p:elements)p->~CDmxElement();return false;}
            elements.push_back(element);element->SetId(e.id);element->SetName(e.name.c_str());
        }
        for(size_t i=0;i<elements.size();++i)for(const auto &a:descriptions[i].attributes) {
            CDmxAttribute *attribute=elements[i]->AddAttribute(symbols[a.name].c_str());
            if(!attribute) {for(auto *p:elements)p->~CDmxElement();return false;}
            Cursor value{c.data,a.end,a.start,c.version};int index;
            if(a.type==AT_STRING) {
                if(c.version>=4) {Symbol(value,index,symbols.size());attribute->SetValue(symbols[index].c_str());}
                else {std::string text;value.String(text);attribute->SetValue(text.c_str());}
            }
            else if(a.type==AT_ELEMENT) {Link(value,index,elements.size());attribute->SetValue(index>=0?elements[index]:nullptr);}
            else if(a.type==AT_ELEMENT_ARRAY) {
                int n;value.Int(n);auto &links=attribute->GetArrayForEdit<CDmxElement*>();
                for(int j=0;j<n;++j) {Link(value,index,elements.size());links.AddToTail(index>=0?elements[index]:nullptr);}
            } else {
                CUtlBuffer payload(c.data+a.start,int(a.end-a.start),CUtlBuffer::READ_ONLY);
                if(!attribute->Unserialize(static_cast<DmAttributeType_t>(a.type),payload)) {
                    for(auto *p:elements)p->~CDmxElement();return false;
                }
            }
        }
        buffer.SeekGet(CUtlBuffer::SEEK_CURRENT,int(c.pos));
        if(!elements.empty())*root=elements[0];return true;
    }
};
bool ReadDMXBinary(CUtlBuffer &buffer,CDmxElement **root) {return CDmxSerializer::Read(buffer,root);}
