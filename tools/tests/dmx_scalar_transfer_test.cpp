#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed\n",__LINE__);exit(10);}}while(0)
template<class Tag, typename Tag::Type Member> struct TestAccess {
 friend typename Tag::Type AccessMember(Tag) { return Member; }
};
struct Transfer { using Type=void(CDmxAttribute::*)(DmAttributeType_t,const void*,int);friend Type AccessMember(Transfer); };
struct Data { using Type=void* CDmxAttribute::*;friend Type AccessMember(Data); };
template struct TestAccess<Transfer,&CDmxAttribute::SetValue>;
template struct TestAccess<Data,&CDmxAttribute::m_pData>;
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");CHECK(out);int cases=0;
 for(int t=AT_INT;t<AT_FIRST_ARRAY_TYPE;++t) {
  if(t==AT_STRING||t==AT_VOID)continue;
  const auto type=static_cast<DmAttributeType_t>(t);const int size=CDmxAttribute::AttributeDataSize(type);
  for(int seed=0;seed<4;++seed)for(int length=0;length<size+4;++length) {
   BeginDMXContext();auto *root=CreateDmxElement("scalar");auto *a=root->AddAttribute("value");
   a->SetValue("prior owned value");unsigned char initial[68],input[68];
   for(int j=0;j<68;++j){initial[j]=(seed+j)%2;input[j]=(seed+j+1)%2;}
   (a->*AccessMember(Transfer{}))(type,initial,size);
   void *address=a->*AccessMember(Data{});CHECK(address);
   (a->*AccessMember(Transfer{}))(type,input,length);CHECK(address==a->*AccessMember(Data{}));
   unsigned char record[72]={};memcpy(record,&t,4);memcpy(record+4,&length,4);memcpy(record+8,address,size);
   for(int j=0;j<size;++j)CHECK(record[8+j]==(j<length?input[j]:initial[j]));
   CHECK(fwrite(record,sizeof(record),1,out)==1);++cases;
#ifdef DMX_SOURCE_TEST
   (a->*AccessMember(Transfer{}))(type,address,size);CHECK(!memcmp(address,record+8,size));
   (a->*AccessMember(Transfer{}))(type,nullptr,-1);CHECK(!memcmp(address,record+8,size));
   a->SetValue("change type");(a->*AccessMember(Transfer{}))(type,input,1);
   auto *fresh=static_cast<unsigned char*>(a->*AccessMember(Data{}));CHECK(fresh[0]==input[0]);
   for(int j=1;j<size;++j)CHECK(fresh[j]==0);
#endif
   CleanupDMX(root);EndDMXContext(true);
  }
 }
 CHECK(!fclose(out));printf("%d scalar transfer cases passed.\n",cases);
}
