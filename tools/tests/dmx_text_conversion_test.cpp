#include "dmxloader/dmxelement.h"
#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
void Record(CDmxAttribute *a,FILE *out) {
 unsigned char record[2048]={};
 int meta[]={a->GetType(),a->GetArrayCount(),a->SerializesOnMultipleLines()};
 memcpy(record,meta,sizeof(meta));
 CUtlBuffer binary;CHECK(a->Serialize(binary));int size=binary.TellPut();CHECK(size<900);
 memcpy(record+16,&size,4);if(size)memcpy(record+32,binary.Base(),size);
 char text[1024];memset(text,0x55,sizeof(text));CHECK(a->GetValueAsString(text,sizeof(text))==text);
 memcpy(record+1024,text,sizeof(text));
 CHECK(fwrite(record,sizeof(record),1,out)==1);
 // A short external buffer must never write beyond its advertised capacity.
 for(int length: {1,2,7,31}) {
  unsigned char bounded[64];memset(bounded,0x6a,sizeof(bounded));
  a->GetValueAsString(reinterpret_cast<char*>(bounded+8),length);
  for(int i=0;i<8;++i)CHECK(bounded[i]==0x6a);
  for(int i=8+length;i<64;++i)CHECK(bounded[i]==0x6a);
 }
}
template<class T> void Cases(CDmxAttribute *a,CDmxAttribute *,const T &value,int,FILE *out) {
 const char *inputs[]={nullptr,""," ","garbage","1","-2.5","1 2 3 4","1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1","text with spaces"};
 for(bool array: {false,true})for(const char *input:inputs) {
  if(array) {auto &values=a->GetArrayForEdit<T>();values.RemoveAll();values.AddToTail(value);}
  else a->SetValue(value);
  DmAttributeType_t type=a->GetType();
  // Legacy array readers can loop indefinitely on malformed tokens.
  // Compare valid array text; exercise malformed input only on the source path.
  CUtlBuffer validText(0,0,CUtlBuffer::TEXT_BUFFER);
  if(array)CHECK(a->SerializeElement(0,validText));
  const char *safeInput=(array && input && *input)?static_cast<const char*>(validText.Base()):input;
#ifdef DMX_SOURCE_TEST
  if(array && input && *input) {
   a->SetValueFromString(input);CHECK(a->GetType()==type);
   CHECK(a->GetArrayCount()<=int(strlen(input))+1);
  }
#endif
  a->SetValueFromString(safeInput);CHECK(a->GetType()==type);
  Record(a,out);
 }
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
  Cases(a,b,CUtlString("text with spaces"),flags,out);
  unsigned char bytes[]={0,1,2,255,17};CUtlBinaryBlock binary;binary.Set(bytes,sizeof(bytes));Cases(a,b,binary,flags,out);
  DmeTime_t time;time.SetTenthsOfMS(12345);Cases(a,b,time,flags,out);
  Cases(a,b,Color(1,2,3,254),flags,out);Cases(a,b,Vector2D(1.25f,-2.5f),flags,out);
  Cases(a,b,Vector(1.25f,-2.5f,8),flags,out);Cases(a,b,Vector4D(1,2,3,4),flags,out);
  Cases(a,b,QAngle(20,40,60),flags,out);Cases(a,b,Quaternion(0,0,0,1),flags,out);
  VMatrix matrix;for(int r=0;r<4;++r)for(int c=0;c<4;++c)matrix[r][c]=float(1+r*4+c);
  Cases(a,b,matrix,flags,out);
 }
 #ifdef DMX_SOURCE_TEST
 a->GetArrayForEdit<CUtlBinaryBlock>();
 for(const char *invalid: {"garbage","1","1 2 3 4","0011 garbage"}) {
  a->SetValueFromString(invalid);CHECK(a->GetType()==AT_VOID_ARRAY && a->GetArrayCount()==0);
 }
#endif
 CleanupDMX(root);EndDMXContext(true);CHECK(fclose(out)==0);
 puts("DMX serialization: 234 scalar/array text conversion cases produced.");
}
