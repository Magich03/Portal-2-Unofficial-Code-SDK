#include "datamodel/dmattributetypes.h"
#include "tier1/utlvector.h"
#include "tier1/utlrbtree.h"
#include "tier1/utlsymbol.h"
#include "tier1/mempool.h"
#include "dmxloader/dmxloader.h"
#include "dmxloader/dmxattribute.h"
#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);}}while(0)
// Explicit template instantiation permits test access without changing class
// declarations or the native MSVC symbol names of private methods.
template<class Tag, typename Tag::Type Member> struct TestAccess {
 friend typename Tag::Type AccessMember(Tag) { return Member; }
};
struct Resize { using Type=void(CDmxAttribute::*)(int);friend Type AccessMember(Resize); };
struct Base { using Type=const void*(CDmxAttribute::*)() const;friend Type AccessMember(Base); };
struct Allocate { using Type=void(CDmxAttribute::*)(DmAttributeType_t);friend Type AccessMember(Allocate); };
struct Transfer { using Type=void(CDmxAttribute::*)(DmAttributeType_t,const void*,int,int,int);friend Type AccessMember(Transfer); };
struct Extract { using Type=void(CDmxAttribute::*)(DmAttributeType_t,void*,int,int,const char*) const;friend Type AccessMember(Extract); };
template struct TestAccess<Extract,&CDmxAttribute::GetArrayValue>;
template struct TestAccess<Resize,&CDmxAttribute::SetArrayCount>;
template struct TestAccess<Base,&CDmxAttribute::GetArrayBase>;
template struct TestAccess<Allocate,&CDmxAttribute::AllocateDataMemory_AndConstruct>;
template struct TestAccess<Transfer,&CDmxAttribute::SetArrayValue>;
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");CHECK(out);
 for(int t=AT_INT_ARRAY;t<AT_TYPE_COUNT;++t) {
  if(t==AT_STRING_ARRAY||t==AT_VOID_ARRAY)continue;
  auto type=static_cast<DmAttributeType_t>(t);int size=CDmxAttribute::AttributeDataSize(CDmxAttribute::ArrayAttributeBasicType(type));
  for(int count=0;count<5;++count)for(int width=0;width<3;++width)for(int padding=0;padding<2;++padding) {
   BeginDMXContext();auto *root=CreateDmxElement("transfer");auto *a=root->AddAttribute("value");
   // Construct the vector before the historical untyped helper is called.
   (a->*AccessMember(Allocate{}))(type);
   const int copied=width==0?1:width==1?size:size+3,stride=copied+padding*7;
   unsigned char source[512]={};for(int i=0;i<count;++i)for(int j=0;j<copied;++j)source[i*stride+j]=(i+j)%2;
   (a->*AccessMember(Transfer{}))(type,source,copied,count,stride);CHECK(a->GetArrayCount()==count);
   unsigned char record[272]={};memcpy(record,&t,4);memcpy(record+4,&count,4);
   if(count){CHECK((a->*AccessMember(Base{}))());memcpy(record+8,(a->*AccessMember(Base{}))(),count*size);}
   for(int i=0;i<count;++i)for(int j=0;j<size;++j)CHECK(record[8+i*size+j]==(j<copied?source[i*stride+j]:0));
   CHECK(fwrite(record,sizeof(record),1,out)==1);
   const char *defaults[]={nullptr,"","7"};
   for(int widthOut=0;widthOut<3;++widthOut)for(int extra=0;extra<2;++extra)for(const char *fallback:defaults) {
    const int destinationSize=widthOut==0?1:widthOut==1?size:size+3;
    const int packed=destinationSize<size?destinationSize:size;
    unsigned char extracted[416];memset(extracted,0xa5,sizeof(extracted));
    (a->*AccessMember(Extract{}))(type,extracted+8,destinationSize,count+extra*2,fallback);
    for(int j=0;j<8;++j)CHECK(extracted[j]==0xa5);
    for(int j=8+(count+extra*2)*packed;j<int(sizeof(extracted));++j)CHECK(extracted[j]==0xa5);
    if(!fallback)for(int j=8+count*packed;j<8+(count+extra*2)*packed;++j)CHECK(extracted[j]==0xa5);
    CHECK(fwrite(extracted,sizeof(extracted),1,out)==1);
   }
#ifdef DMX_SOURCE_TEST
   // The archive ignores destination count and can overrun a short structure.
   // Exercise the corrected bound only in the source implementation.
   unsigned char bounded[80];memset(bounded,0xa5,sizeof(bounded));
   (a->*AccessMember(Extract{}))(type,bounded+8,size,1,nullptr);
   for(int j=8+(count?size:0);j<int(sizeof(bounded));++j)CHECK(bounded[j]==0xa5);
#endif
   (a->*AccessMember(Resize{}))(0);CHECK(a->GetArrayCount()==0);
   CleanupDMX(root);EndDMXContext(true);
  }
 }
 puts("330 strided/truncated/padded array transfer cases passed.");CHECK(!fclose(out));
}
