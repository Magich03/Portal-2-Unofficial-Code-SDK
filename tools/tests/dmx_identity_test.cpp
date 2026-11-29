#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);return 10;} } while(0)
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 static_assert(sizeof(CDmxElement)==52,"Inspected Win32 element layout");
 CHECK(!CreateDmxElement("outside"));
 const char *types[]={"DmElement","dmelement","","CustomType","customtype",nullptr};
 std::vector<UniqueId_t> ids;
 for(int cycle=0;cycle<8;++cycle) {
  BeginDMXContext();CDmxElement *first=nullptr;
  for(const char *type:types) {
   CDmxElement *element=CreateDmxElement(type);CHECK(element);if(!first)first=element;
   CHECK(element->AttributeCount()==0);
   const UniqueId_t &id=element->GetId();bool valid=false;for(unsigned char b:id.m_Value)valid|=b!=0;CHECK(valid);
   for(const auto &previous:ids)CHECK(memcmp(&previous,&id,sizeof(id))!=0);ids.push_back(id);
   CUtlSymbolLarge raw;memcpy(&raw,reinterpret_cast<const unsigned char*>(element)+44,sizeof(raw));
   CHECK(raw==element->GetType());
   char name[64]={};const char *actual=element->GetTypeString();CHECK(actual && strlen(actual)<sizeof(name));strcpy(name,actual);
   int idOffset=int(reinterpret_cast<const char*>(&id)-reinterpret_cast<const char*>(element));CHECK(idOffset==28);
   int values[6]={sizeof(CDmxElement),element->AttributeCount(),idOffset,raw==element->GetType(),valid,element->GetType()==first->GetType()};
   CHECK(fwrite(values,sizeof(values),1,out)==1 && fwrite(name,sizeof(name),1,out)==1);
  }
  EndDMXContext(cycle%2!=0);CHECK(!CreateDmxElement("outside"));
 }
 CHECK(fclose(out)==0);puts("DMX identity: 48 elements, type interning, UUID uniqueness, empty attribute lists, layout and context boundaries passed.");
}
