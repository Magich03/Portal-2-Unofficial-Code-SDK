#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
template<class T> void Cases(CDmxAttribute *a,CDmxAttribute *b,const T &value,int flags,FILE *out) {
 auto &values=a->GetArrayForEdit<T>();values.RemoveAll();
 for(int i=0;i<3;++i)values.AddToTail(value);
 b->SetValue(9123); // First append must replace the prior scalar type.
 for(int index=0;index<3;++index) {
  unsigned char record[4096]={};CUtlBuffer encoded(0,0,flags);
  CHECK(a->SerializeElement(index,encoded));int size=encoded.TellPut();CHECK(size<1900);
  CUtlBuffer input(encoded.Base(),size,flags|CUtlBuffer::READ_ONLY);
  bool read=b->UnserializeElement(a->GetType(),input);CHECK(read && b->GetArrayCount()==index+1);
  CUtlBuffer roundtrip(0,0,flags);CHECK(b->SerializeElement(index,roundtrip));
  int size2=roundtrip.TellPut();CHECK(size2<1900);
  int meta[]={a->GetType(),flags,index,size,read,input.TellGet(),size2,b->GetArrayCount()};
  memcpy(record,meta,sizeof(meta));if(size)memcpy(record+128,encoded.Base(),size);
  if(size2)memcpy(record+2048,roundtrip.Base(),size2);
  CHECK(fwrite(record,sizeof(record),1,out)==1);
 }
 CUtlBuffer empty(0,0,flags);int previous=b->GetArrayCount();
 bool readEmpty=b->UnserializeElement(a->GetType(),empty);
 CHECK(b->GetArrayCount()==previous+(readEmpty?1:0));
#ifdef DMX_SOURCE_TEST
 CUtlBuffer invalid(0,0,flags);
 CHECK(!a->SerializeElement(-1,invalid));CHECK(!a->SerializeElement(3,invalid));CHECK(invalid.TellPut()==0);
#endif
}
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 BeginDMXContext();auto *root=CreateDmxElement("serialization");
 auto *a=root->AddAttribute("value");auto *b=root->AddAttribute("decoded");
 CUtlBuffer unsupported;CHECK(!a->Serialize(unsupported));
 a->SetValue(static_cast<CDmxElement*>(nullptr));CHECK(!a->Serialize(unsupported));
 a->GetArrayForEdit<CDmxElement*>();CHECK(!a->Serialize(unsupported));
 for(int flags: {0,int(CUtlBuffer::TEXT_BUFFER)}) {
  Cases(a,b,-12345,flags,out);Cases(a,b,-123.25f,flags,out);Cases(a,b,true,flags,out);
  Cases(a,b,CUtlString("text with spaces"),flags,out);
  unsigned char bytes[]={0,1,2,255,17};CUtlBinaryBlock binary;binary.Set(bytes,sizeof(bytes));Cases(a,b,binary,flags,out);
  DmeTime_t time;time.SetTenthsOfMS(12345);Cases(a,b,time,flags,out);
  Cases(a,b,Color(1,2,3,254),flags,out);Cases(a,b,Vector2D(1.25f,-2.5f),flags,out);
  Cases(a,b,Vector(1.25f,-2.5f,8),flags,out);Cases(a,b,Vector4D(1,2,3,4),flags,out);
  Cases(a,b,QAngle(20,40,60),flags,out);Cases(a,b,Quaternion(0,0,0,1),flags,out);
  VMatrix matrix;for(int r=0;r<4;++r)for(int c=0;c<4;++c)matrix[r][c]=float(1+r*4+c);
  Cases(a,b,matrix,flags,out);
 }
 CleanupDMX(root);EndDMXContext(true);CHECK(fclose(out)==0);
 puts("DMX serialization: 78 per-element binary/text records, append and empty-input results produced.");
}
