#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>
#include <unordered_map>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed: %s\n",__LINE__,path);return 10;}}while(0)
int main(int argc,char **argv) {
 if(argc!=3)return 2;FILE *list=fopen(argv[1],"r"),*out=fopen(argv[2],"wb");if(!list||!out)return 3;char path[2048];int files=0;
 while(fgets(path,sizeof(path),list)) {
  path[strcspn(path,"\r\n")]=0;if(!path[0])continue;
  FILE *f=fopen(path,"rb");CHECK(f);fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);std::vector<char> bytes(size);CHECK(fread(bytes.data(),size,1,f)==1);fclose(f);
  BeginDMXContext();CDmxElement *root=nullptr;CUtlBuffer buffer(bytes.data(),size,CUtlBuffer::READ_ONLY);
  CHECK(UnserializeDMX(buffer,&root)&&root);CHECK(buffer.TellGet()==size);
  std::vector<CDmxElement*> elements{root};std::unordered_map<CDmxElement*,int> index;index[root]=0;CUtlBuffer canonical;
  auto link=[&](CDmxElement *e){if(!e)return -1;auto found=index.find(e);if(found!=index.end())return found->second;int n=int(elements.size());index[e]=n;elements.push_back(e);return n;};
  for(size_t i=0;i<elements.size();++i) {
   auto *e=elements[i];canonical.PutString(e->GetTypeString());canonical.Put(e->GetId().m_Value,16);
   std::vector<const CDmxAttribute*> attributes;for(int j=0;j<e->AttributeCount();++j)attributes.push_back(e->GetAttribute(j));
   std::sort(attributes.begin(),attributes.end(),[](const CDmxAttribute *a,const CDmxAttribute *b){return strcmp(a->GetName(),b->GetName())<0;});
   canonical.PutInt(int(attributes.size()));
   for(auto *a:attributes) {
    canonical.PutString(a->GetName());canonical.PutInt(a->GetType());
    if(a->GetType()==AT_ELEMENT)canonical.PutInt(link(a->GetValue<CDmxElement*>()));
    else if(a->GetType()==AT_ELEMENT_ARRAY) {const auto &array=a->GetArray<CDmxElement*>();canonical.PutInt(array.Count());for(int j=0;j<array.Count();++j)canonical.PutInt(link(array[j]));}
    else CHECK(a->Serialize(canonical));
   }
  }
  int length=canonical.TellPut();CHECK(fwrite(&length,4,1,out)==1);CHECK(fwrite(canonical.Base(),length,1,out)==1);
  printf("decoded %s: %u elements\n",path,unsigned(elements.size()));fflush(stdout);CleanupDMX(root);EndDMXContext(true);++files;
 }
 fclose(list);CHECK(!fclose(out));printf("%d retail graphs decoded\n",files);
}
