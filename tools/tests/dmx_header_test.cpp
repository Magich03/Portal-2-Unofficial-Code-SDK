#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed\n",__LINE__);return 10;}}while(0)
int main(int argc,char **argv) {
 if(argc!=3)return 2;FILE *out=fopen(argv[1],"wb");CHECK(out);
 for(int text=0;text<2;++text) {
  std::string path=std::string(argv[2])+"/graph-1-"+(text?"text.dmx":"binary.dmx");
  FILE *f=fopen(path.c_str(),"rb");CHECK(f);fseek(f,0,SEEK_END);int n=ftell(f);rewind(f);
  std::vector<char> original(n);CHECK(fread(original.data(),n,1,f)==1);fclose(f);
  size_t body=text?std::string(original.data(),n).find("-->")+3:strlen(original.data())+1;
  const std::string encoding=text?"keyvalues2 1":"binary 5";
  std::vector<std::string> headers={
   "<!-- dmx encoding "+encoding+" format dmx 1 -->\n",
   "<!-- dmx encoding "+encoding+" format pcf 2 -->\n",
   " \t\r\n<!-- dmx encoding "+encoding+" format model 22 -->\r\n",
   "<!--DMX encoding "+encoding+" format dmx 1-->",
   "<!-- dmx encoding\t"+encoding+"\tformat\tother\t3 -->\n",
   text?"<!-- dmx encoding KEYVALUES2 1 format dmx 1 -->":"<!-- dmx encoding BINARY 5 format dmx 1 -->",
   "<!-- dmx encoding "+encoding+" format dmx 1 -->",
   "<!-- dmx encoding bad 1 format dmx 1 -->",
   "<!-- dmx encoding "+encoding+" format dmx -->",
   "<!-- dmx nonsense "+encoding+" format dmx 1 -->",
   text?"<!-- DMXVersion keyvalues2_v1 -->":"<!-- dmx encoding binary 6 format dmx 1 -->",
   text?"<!-- DMXVersion keyvalues2_flat_v1 -->":"<!-- dmx encoding binary 9 format dmx 1 -->",
   text?"<!-- dmx encoding keyvalues2 42 format dmx 1 -->":"<!-- dmx encoding binary -1 format dmx 1 -->"
  };
  for(const auto &header:headers) {
   std::vector<char> bytes(header.begin(),header.end());if(!text)bytes.push_back(0);
   bytes.insert(bytes.end(),original.begin()+body,original.end());
   BeginDMXContext();CUtlBuffer buffer(bytes.data(),int(bytes.size()),CUtlBuffer::READ_ONLY|(text?CUtlBuffer::TEXT_BUFFER:0));
   CDmxElement *root=nullptr;int record[2]={UnserializeDMX(buffer,&root)?1:0,0};
   if(record[0]){CHECK(root);record[1]=root->GetValue<int>("number");CHECK(record[1]==123);}
   if(root)CleanupDMX(root);EndDMXContext(true);CHECK(fwrite(record,sizeof(record),1,out)==1);
  }
 }
 CHECK(!fclose(out));puts("DMX header matrix completed: 26 cases.");
}
