#include "dmxfile_internal.h"
#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
int main(int argc,char **argv) {
 if(argc!=2 && argc!=3)return 2;int rejected=0;
 bool text=false;
#ifdef DMX_TEXT_READER
 text=true;
#endif
#ifdef DMX_REFERENCE_READER
 text=argc==3 && !strcmp(argv[2],"text");
#endif
 for(int graph=0;graph<4;++graph) {
  char path[1024];sprintf(path,"%s/graph-%d-%s.dmx",argv[1],graph,text?"text":"binary");FILE *f=fopen(path,"rb");CHECK(f);
  fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);std::vector<unsigned char> bytes(size);CHECK(fread(bytes.data(),size,1,f)==1);fclose(f);
  BeginDMXContext();CUtlBuffer input(bytes.data(),size,CUtlBuffer::READ_ONLY|(text?CUtlBuffer::TEXT_BUFFER:0));CDmxElement *root=nullptr;
#ifdef DMX_REFERENCE_READER
  bool loaded=UnserializeDMX(input,&root);
  if(text && graph==2) {CHECK(!loaded);EndDMXContext(true);continue;}
  CHECK(loaded&&root);
#elif defined(DMX_TEXT_READER)
  CHECK(UnserializeDMX(input,&root)&&root);
#else
  CHECK(UnserializeDMX(input,&root)&&root);
#endif
  if(!text)CHECK(input.TellGet()==size);
  CHECK(strcmp(root->GetTypeString(),"FixtureRoot")==0);
  for(int i=0;i<16;++i)CHECK(root->GetId().m_Value[i]==i+1);
  CHECK(graph==0 ? (text ? root->AttributeCount()<=1 : root->AttributeCount()==1) : root->AttributeCount()==(graph==1?5:8));
  if(graph) {
   CHECK(root->GetValue<int>("number")==123 && strcmp(root->GetName(),"root name")==0);
   CHECK(root->GetArray<int>("numbers").Count()==2 && root->GetArray<int>("numbers")[0]==-7);
   const auto &binary=root->GetValue<CUtlBinaryBlock>("bytes");CHECK(binary.Length()==3 && static_cast<const unsigned char*>(binary.Get())[1]==255);
   CHECK(strcmp(root->GetValueString("message"),"spaces \"quotes\" \\ slash\nnewline")==0);
  }
  if(graph>=2) {
   auto *child=root->GetValue<CDmxElement*>("child");CHECK(child && child==root->GetValue<CDmxElement*>("shared"));
   CHECK(child->GetValue<CDmxElement*>("parent")==root);
   const auto &links=root->GetArray<CDmxElement*>("links");CHECK(links.Count()==(graph==2?3:2));
   CHECK(links[0]==child && links[links.Count()-1]==root);if(graph==2)CHECK(!links[1]);
  }
#ifndef DMX_REFERENCE_READER
  if(argc==3) {
   CUtlBuffer encoded;CHECK(SerializeDMX(encoded,root));
   sprintf(path,"%s/graph-%d-binary.dmx",argv[2],graph);FILE *out=fopen(path,"wb");CHECK(out);
   CHECK(fwrite(encoded.Base(),encoded.TellPut(),1,out)==1);CHECK(fclose(out)==0);
   CUtlBuffer textOut(0,0,CUtlBuffer::TEXT_BUFFER);CHECK(SerializeDMX(textOut,root));
   sprintf(path,"%s/graph-%d-text.dmx",argv[2],graph);out=fopen(path,"wb");CHECK(out);
   CHECK(fwrite(textOut.Base(),textOut.TellPut(),1,out)==1);CHECK(fclose(out)==0);
  }
#endif
#ifndef DMX_REFERENCE_READER
  // Public API must reject an encoding/mode mismatch without returning a graph.
  CUtlBuffer wrong(bytes.data(),size,CUtlBuffer::READ_ONLY|(text?0:CUtlBuffer::TEXT_BUFFER));
  CDmxElement *other=reinterpret_cast<CDmxElement*>(1);
  CHECK(!UnserializeDMX(wrong,&other) && !other);
  CHECK(!UnserializeDMX(input,nullptr));
  // Reading from a nonzero cursor must preserve the prefix and consume the graph.
  std::vector<unsigned char> prefixed(7,0x5a);prefixed.insert(prefixed.end(),bytes.begin(),bytes.end());
  CUtlBuffer offset(prefixed.data(),static_cast<int>(prefixed.size()),CUtlBuffer::READ_ONLY|(text?CUtlBuffer::TEXT_BUFFER:0));
  offset.SeekGet(CUtlBuffer::SEEK_HEAD,7);
  CHECK(UnserializeDMX(offset,&other) && other);
  CHECK(offset.TellGet()==static_cast<int>(prefixed.size()));
  CHECK(!strcmp(other->GetTypeString(),root->GetTypeString()));
  CleanupDMX(other);
#endif
  CleanupDMX(root);EndDMXContext(true);
#ifndef DMX_REFERENCE_READER
  for(int length=0;!text && length<size;++length) {
   CUtlBuffer cut(bytes.data(),length,CUtlBuffer::READ_ONLY);root=reinterpret_cast<CDmxElement*>(1);
   CHECK(!ReadDMXBinary(cut,&root) && !root);++rejected;
  }
#endif
 }
#ifdef DMX_TEXT_READER
 const char *nested=R"dmx(<!-- dmx encoding keyvalues2 1 format dmx 1 -->
 "Root" {
  "id" "elementid" "04030201-0605-0807-090a-0b0c0d0e0f10"
  // Inline elements can be referenced back to the root.
  "child" "Child" { "number" "int" "42" "parent" "element" "04030201-0605-0807-090a-0b0c0d0e0f10" }
  "links" "element_array" [ "Other" { "label" "string" "nested" }, "element" "" ]
  "empty" "float_array" []
 })dmx";
 BeginDMXContext();CUtlBuffer nestedBuffer(nested,int(strlen(nested)),CUtlBuffer::TEXT_BUFFER|CUtlBuffer::READ_ONLY);CDmxElement *nestedRoot=nullptr;
 CHECK(ReadDMXKeyValues2(nestedBuffer,&nestedRoot)&&nestedRoot);
 auto *child=nestedRoot->GetValue<CDmxElement*>("child");CHECK(child && child->GetValue<int>("number")==42);
 CHECK(child->GetValue<CDmxElement*>("parent")==nestedRoot);
 const auto &links=nestedRoot->GetArray<CDmxElement*>("links");CHECK(links.Count()==2 && !links[1]);
 CHECK(strcmp(links[0]->GetValueString("label"),"nested")==0);
 CHECK(nestedRoot->GetAttribute("empty")->GetType()==AT_FLOAT_ARRAY && nestedRoot->GetArray<float>("empty").Count()==0);
 CleanupDMX(nestedRoot);EndDMXContext(true);
 const char *bad[]={"\"Root\" {", "\"Root\" { \"x\" \"int\" }", "\"Root\" { \"x\" \"bogus\" \"1\" }",
 "\"Root\" { \"x\" \"int\" \"1\" \"x\" \"int\" \"2\" }",
 "\"Root\" { \"x\" \"int_array\" [ \"1\" \"2\" ] }",
 "\"Root\" { \"x\" \"element\" \"04030201-0605-0807-090a-0b0c0d0e0f10\" }",
 "\"Root\" { \"id\" \"elementid\" \"bad-id\" }"};
 for(const char *body:bad) {
  char input[1024];sprintf(input,"<!-- dmx encoding keyvalues2 1 format dmx 1 -->\n%s",body);
  CUtlBuffer malformed(input,int(strlen(input)),CUtlBuffer::TEXT_BUFFER|CUtlBuffer::READ_ONLY);
  CDmxElement *result=reinterpret_cast<CDmxElement*>(1);CHECK(!ReadDMXKeyValues2(malformed,&result)&&!result);
 }
 puts("Text reader: nested elements, inline arrays, comments, empty arrays and seven malformed inputs passed.");
#endif
 printf("Binary DMX5: four native graph loads and %d truncated-file rejections passed.\n",rejected);
}
