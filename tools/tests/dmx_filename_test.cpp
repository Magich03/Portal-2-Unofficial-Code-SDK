#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include "filesystem.h"
#include "tier1/utlbuffer.h"
#include "dmxloader/dmxelement.h"
#include "dmx_test_filesystem.h"
IFileSystem *g_pFullFileSystem=nullptr;
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);return 10;} } while(0)
int main(int argc,char **argv) {
 if(argc!=3)return 2;
 DmxFileSystem host;g_pFullFileSystem=&host;
 for(int graph=0;graph<4;++graph)for(int text=0;text<2;++text)for(int mounted=0;mounted<2;++mounted) {
  BeginDMXContext();host.expectedID=mounted?"GAME":nullptr;
  std::string leaf="graph-"+std::to_string(graph)+(text?"-text.dmx":"-binary.dmx");
  std::string input=std::string(argv[1])+"/"+leaf,output=std::string(argv[2])+"/"+leaf;
  CDmxElement *root=nullptr,*copy=nullptr;
  CHECK(UnserializeDMX(input.c_str(),host.expectedID,text!=0,&root));
  CHECK(SerializeDMX(output.c_str(),host.expectedID,text!=0,root));
  CHECK(UnserializeDMX(output.c_str(),host.expectedID,text!=0,&copy));
  CHECK(!memcmp(root->GetId().m_Value,copy->GetId().m_Value,16));
  CHECK(!strcmp(root->GetTypeString(),copy->GetTypeString()));
  if(graph)CHECK(copy->GetValue<int>("number")==123);
  if(graph>=2)CHECK(copy->GetValue<CDmxElement*>("child")->GetValue<CDmxElement*>("parent")==copy);
  CleanupDMX(copy);copy=reinterpret_cast<CDmxElement*>(1);
  host.shortRead=true;CHECK(!UnserializeDMX(input.c_str(),host.expectedID,text!=0,&copy)&&!copy);host.shortRead=false;
  host.hugeSize=true;CHECK(!UnserializeDMX(input.c_str(),host.expectedID,text!=0,&copy)&&!copy);host.hugeSize=false;
  CHECK(!UnserializeDMX(input.c_str(),host.expectedID,!text,&copy)&&!copy);
  std::string failure=std::string(argv[2])+"/failure.dmx";
  host.shortWrite=true;CHECK(!SerializeDMX(failure.c_str(),host.expectedID,text!=0,root));host.shortWrite=false;
  host.badFlush=true;CHECK(!SerializeDMX(failure.c_str(),host.expectedID,text!=0,root));host.badFlush=false;
  CHECK(!SerializeDMX(failure.c_str(),host.expectedID,text!=0,nullptr));
  CHECK(!UnserializeDMX("missing-dmx-file",host.expectedID,text!=0,&copy)&&!copy);
  CHECK(!SerializeDMX("missing-dmx-directory/file.dmx",host.expectedID,text!=0,root));
  CHECK(host.opens==host.closes);
  CleanupDMX(root);EndDMXContext(true);
 }
 // Explicitly exercise relative, unmounted paths through GetCurrentDirectory.
 host.expectedID=nullptr;CHECK(_chdir(argv[2])==0);BeginDMXContext();
 CDmxElement *root=nullptr;CHECK(UnserializeDMX("graph-1-binary.dmx",nullptr,false,&root));
 CHECK(SerializeDMX("relative.dmx",nullptr,true,root));CleanupDMX(root);EndDMXContext(true);
 CHECK(host.opens==host.closes);
 FILE *empty=fopen("empty.dmx","wb");CHECK(empty);CHECK(!fclose(empty));
 root=reinterpret_cast<CDmxElement*>(1);
 CHECK(!UnserializeDMX("empty.dmx",nullptr,false,&root)&&!root);
 CHECK(!UnserializeDMX("empty.dmx",nullptr,true,&root)&&!root);
 FILE *sentinel=fopen("preserved.dmx","wb");CHECK(sentinel);CHECK(fwrite("keep",4,1,sentinel)==1);CHECK(!fclose(sentinel));
 BeginDMXContext();root=CreateDmxElement("Invalid");CHECK(root);root->AddAttribute("unknown");
 CHECK(!SerializeDMX("preserved.dmx",nullptr,false,root));
 CHECK(!SerializeDMX("preserved.dmx",nullptr,true,root));
 CleanupDMX(root);EndDMXContext(true);
 sentinel=fopen("preserved.dmx","rb");CHECK(sentinel);char contents[5]={};CHECK(fread(contents,1,5,sentinel)==4);CHECK(!memcmp(contents,"keep",4));CHECK(!fclose(sentinel));
 CHECK(host.opens==host.closes);
 g_pFullFileSystem=nullptr;root=reinterpret_cast<CDmxElement*>(1);
 CHECK(!UnserializeDMX("relative.dmx",nullptr,true,&root)&&!root);
 CHECK(!SerializeDMX("relative.dmx",nullptr,true,nullptr));
 puts("DMX filenames: 16 roundtrips, path IDs, relative paths, read/write/flush failures, oversized input and absent service passed.");
}
