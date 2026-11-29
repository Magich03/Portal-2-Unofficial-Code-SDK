#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
void Record(CDmxElement *element,FILE *out) {
 unsigned char record[512]={};int count=element->AttributeCount();memcpy(record,&count,4);
 CHECK(strlen(element->GetName())<60);strcpy(reinterpret_cast<char*>(record+4),element->GetName());
 // Record known-name lookups rather than allocator-dependent symbol order.
 const char *keys[]={"name","first","second","renamed","FIRST","binary","missing"};
 for(int i=0;i<7;++i) {
  const CDmxAttribute *a=element->GetAttribute(keys[i]);int type=a?a->GetType():-1;
  memcpy(record+64+i*64,&type,4);
  if(a) {char *value=reinterpret_cast<char*>(record+68+i*64);a->GetValueAsString(value,60);}
 }
 CHECK(fwrite(record,sizeof(record),1,out)==1);
}
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 for(int cycle=0;cycle<8;++cycle) {
  BeginDMXContext();CDmxElement *root=CreateDmxElement("editing"),*other=CreateDmxElement("other");
  CHECK(!*root->GetName());Record(root,out);
  root->SetName("element name");CHECK(strcmp(root->GetName(),"element name")==0);Record(root,out);
  auto *first=root->SetValue("first",23);auto *second=root->SetValue("second","owned string");Record(root,out);
  root->LockForChanges(true);root->LockForChanges(true);
  root->RemoveAttribute("missing");root->RemoveAttributeByPtr(other->SetValue("first",99));
  CHECK(root->AttributeCount()==3);root->RenameAttribute("first","FIRST");
  CHECK(root->GetAttribute("first")==first && !root->HasAttribute("FIRST"));Record(root,out);
  root->RenameAttribute("first","second");CHECK(root->GetAttribute("first")==first);Record(root,out);
  root->RemoveAttributeByPtr(second);CHECK(!root->HasAttribute("second"));Record(root,out);
  root->LockForChanges(false);root->LockForChanges(false);
  root->RenameAttribute("first","renamed");Record(root,out);
  root->RemoveAttributeByPtr(first);CHECK(root->AttributeCount()==1);Record(root,out);
  unsigned char bytes[]={0,1,255,4};root->SetValue("binary",static_cast<void*>(bytes),sizeof(bytes));bytes[1]=7;
  CHECK(static_cast<const unsigned char*>(root->GetValue<CUtlBinaryBlock>("binary").Get())[1]==1);Record(root,out);
  root->RemoveAttribute("binary");root->SetName(nullptr);CHECK(!*root->GetName());Record(root,out);
  root->RemoveAllAttributes();CHECK(root->AttributeCount()==0);Record(root,out);
#ifdef DMX_SOURCE_TEST
  auto *left=root->SetValue("left",1);root->SetValue("middle",2);root->SetValue("right",3);
  char newName[48];sprintf(newName,"new-sort-key-%d",cycle);
  root->RenameAttribute("left",newName);
  CHECK(root->GetAttribute(newName)==left && !root->HasAttribute("left"));
  CHECK(root->GetValue<int>("middle")==2 && root->GetValue<int>("right")==3);
#endif
  CleanupDMX(root);CleanupDMX(other);EndDMXContext(cycle%2!=0);
 }
 CHECK(fclose(out)==0);puts("DMX editing: 88 snapshots, nested locks, name changes and owned-value removal passed.");
}
