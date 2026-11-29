#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
template<class T> void Cases(CDmxAttribute *a,CDmxAttribute *b,const T &value,int,FILE *out) {
 a->SetValue(value);b->SetValue("previous owned value");
 b->SetValue(static_cast<const CDmxAttribute*>(a));
 unsigned char record[256]={};CUtlBuffer binary;CHECK(b->Serialize(binary));
 int size=binary.TellPut(),type=b->GetType();CHECK(size<248);
 memcpy(record,&type,4);memcpy(record+4,&size,4);if(size)memcpy(record+8,binary.Base(),size);
 CHECK(fwrite(record,sizeof(record),1,out)==1);
#ifdef DMX_SOURCE_TEST
 b->SetValue(static_cast<const CDmxAttribute*>(b));CHECK(b->GetType()==a->GetType());
 auto &values=a->GetArrayForEdit<T>();values.RemoveAll();values.AddToTail(value);values.AddToTail(value);
 b->SetValue(static_cast<const CDmxAttribute*>(a));CHECK(b->GetArrayCount()==2);
 CHECK(b->GetArray<T>().Base()!=values.Base());
 values.RemoveAll();CHECK(b->GetArrayCount()==2);
 b->SetValue(static_cast<const CDmxAttribute*>(b));CHECK(b->GetArrayCount()==2);
#endif
}
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 BeginDMXContext();auto *root=CreateDmxElement("serialization");
 auto *a=root->AddAttribute("value");auto *b=root->AddAttribute("decoded");
 CUtlBuffer unsupported;CHECK(!a->Serialize(unsupported));
 a->SetValue(static_cast<CDmxElement*>(nullptr));CHECK(!a->Serialize(unsupported));
 a->GetArrayForEdit<CDmxElement*>();CHECK(!a->Serialize(unsupported));
 for(int flags: {0}) {
  Cases(a,b,-12345,flags,out);Cases(a,b,-123.25f,flags,out);Cases(a,b,true,flags,out);

  unsigned char bytes[]={0,1,2,255,17};CUtlBinaryBlock binary;binary.Set(bytes,sizeof(bytes));
  DmeTime_t time;time.SetTenthsOfMS(12345);Cases(a,b,time,flags,out);
  Cases(a,b,Color(1,2,3,254),flags,out);Cases(a,b,Vector2D(1.25f,-2.5f),flags,out);
  Cases(a,b,Vector(1.25f,-2.5f,8),flags,out);Cases(a,b,Vector4D(1,2,3,4),flags,out);
  Cases(a,b,QAngle(20,40,60),flags,out);Cases(a,b,Quaternion(0,0,0,1),flags,out);
  VMatrix matrix;for(int r=0;r<4;++r)for(int c=0;c<4;++c)matrix[r][c]=float(1+r*4+c);
  Cases(a,b,matrix,flags,out);
 }
#ifdef DMX_SOURCE_TEST
 unsigned char bytes[]={0,1,2,255,17};
 a->SetValue("independent text");b->SetValue(static_cast<const CDmxAttribute*>(a));
 CHECK(b->GetValueString()!=a->GetValueString());a->SetValue("changed");CHECK(strcmp(b->GetValueString(),"independent text")==0);
 a->SetValue(bytes,sizeof(bytes));b->SetValue(static_cast<const CDmxAttribute*>(a));
 CHECK(a->GetValue<CUtlBinaryBlock>().Get()!=b->GetValue<CUtlBinaryBlock>().Get());
 a->SetToDefaultValue();CHECK(b->GetValue<CUtlBinaryBlock>().Length()==sizeof(bytes));
 auto &strings=a->GetArrayForEdit<CUtlString>();strings.AddToTail(CUtlString("array text"));
 b->SetValue(static_cast<const CDmxAttribute*>(a));strings.RemoveAll();CHECK(strcmp(b->GetArray<CUtlString>()[0].String(),"array text")==0);
 auto &blocks=a->GetArrayForEdit<CUtlBinaryBlock>();blocks.SetCount(1);blocks[0].Set(bytes,sizeof(bytes));
 b->SetValue(static_cast<const CDmxAttribute*>(a));blocks.RemoveAll();CHECK(b->GetArray<CUtlBinaryBlock>()[0].Length()==sizeof(bytes));
 a->SetValue(root);b->SetValue(static_cast<const CDmxAttribute*>(a));CHECK(b->GetValue<CDmxElement*>()==root);
 auto &links=a->GetArrayForEdit<CDmxElement*>();links.AddToTail(root);
 b->SetValue(static_cast<const CDmxAttribute*>(a));CHECK(b->GetArray<CDmxElement*>()[0]==root);
 auto *unknown=root->AddAttribute("unknown");b->SetValue(static_cast<const CDmxAttribute*>(unknown));CHECK(b->GetType()==AT_UNKNOWN);
 b->SetValue(static_cast<const CDmxAttribute*>(nullptr));CHECK(b->GetType()==AT_UNKNOWN);
#endif
 CleanupDMX(root);EndDMXContext(true);CHECK(fclose(out)==0);
 puts("DMX serialization: 11 scalar copies compared; source ownership and all array copies checked.");
}
