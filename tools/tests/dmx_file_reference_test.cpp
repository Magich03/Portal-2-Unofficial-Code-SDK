#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
void SetFixtureId(CDmxElement *element,int seed) {
 // The fixture owns this non-const element; fix IDs for reproducible files.
 UniqueId_t &id=const_cast<UniqueId_t&>(element->GetId());
 for(int i=0;i<16;++i)id.m_Value[i]=static_cast<unsigned char>(seed+i);
}
int main(int argc,char **argv) {
 if(argc!=2)return 2;
 for(int graph=0;graph<4;++graph)for(int text=0;text<2;++text) {
  BeginDMXContext();CDmxElement *root=CreateDmxElement("FixtureRoot");SetFixtureId(root,1);
  if(graph) {
   root->SetName("root name");root->SetValue("number",123);root->SetValue("message","spaces \"quotes\" \\ slash\nnewline");
   auto &array=root->AddAttribute("numbers")->GetArrayForEdit<int>();array.AddToTail(-7);array.AddToTail(42);
   unsigned char data[]={0,255,3};root->SetValue("bytes",static_cast<void*>(data),sizeof(data));
  }
  if(graph>=2) {
   auto *child=CreateDmxElement("FixtureChild");SetFixtureId(child,33);child->SetName("child");
   root->SetValue("child",child);root->SetValue("shared",child);child->SetValue("parent",root);
   auto &links=root->AddAttribute("links")->GetArrayForEdit<CDmxElement*>();
   links.AddToTail(child);if(graph==2)links.AddToTail(nullptr);links.AddToTail(root);
  }
  int flags=text?CUtlBuffer::TEXT_BUFFER:0;CUtlBuffer encoded(0,0,flags);
  CHECK(SerializeDMX(encoded,root,"fixture.dmx"));
  char path[1024];sprintf(path,"%s/graph-%d-%s.dmx",argv[1],graph,text?"text":"binary");
  FILE *out=fopen(path,"wb");CHECK(out);CHECK(fwrite(encoded.Base(),encoded.TellPut(),1,out)==1);CHECK(fclose(out)==0);
  CUtlBuffer input(encoded.Base(),encoded.TellPut(),flags|CUtlBuffer::READ_ONLY);CDmxElement *read=nullptr;
  bool decoded=UnserializeDMX(input,&read,"fixture.dmx");
  if(graph==2 && text) {
   CHECK(!decoded);
   printf("graph=2 text=1 bytes=%d expected_legacy_null_array_failure=yes\n",encoded.TellPut());
   CleanupDMX(root);EndDMXContext(true);continue;
  }
  CHECK(decoded && read);
  CHECK(strcmp(read->GetTypeString(),"FixtureRoot")==0);
  CHECK(memcmp(&read->GetId(),&root->GetId(),sizeof(UniqueId_t))==0);
  if(graph) {
   CHECK(strcmp(read->GetName(),"root name")==0 && read->GetValue<int>("number")==123);
   CHECK(strcmp(read->GetValueString("message"),root->GetValueString("message"))==0);
   CHECK(read->GetArray<int>("numbers").Count()==2 && read->GetArray<int>("numbers")[1]==42);
  }
  if(graph>=2) {
   auto *child=read->GetValue<CDmxElement*>("child");CHECK(child);
   CHECK(child==read->GetValue<CDmxElement*>("shared"));
   CHECK(child->GetValue<CDmxElement*>("parent")==read);
   const auto &links=read->GetArray<CDmxElement*>("links");CHECK(links.Count()==(graph==2?3:2));
   CHECK(links[0]==child && links[links.Count()-1]==read);if(graph==2)CHECK(!links[1]);
  }
  printf("graph=%d text=%d bytes=%d attributes=%d roundtrip=ok\n",graph,text,encoded.TellPut(),read->AttributeCount());
  CleanupDMX(read);CleanupDMX(root);EndDMXContext(true);
 }
}
