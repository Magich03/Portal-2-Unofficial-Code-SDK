#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"failed line %d\n",__LINE__);exit(10);} } while(0)
void Record(CDmxAttribute *a,const void *data,int length,FILE *out) {
 unsigned char record[72]={};int type=a->GetType();int count=a->GetArrayCount();
 memcpy(record,&type,4);memcpy(record+4,&count,4);
 CHECK(length<=64);if(length)memcpy(record+8,data,length);
 CHECK(fwrite(record,sizeof(record),1,out)==1);
}
template<class T> void Scalar(CDmxAttribute *a,const T &value,FILE *out) {
 a->SetValue(value);const T *address=&a->GetValue<T>();
 a->SetToDefaultValue();CHECK(address==&a->GetValue<T>());
 Record(a,address,sizeof(T),out);a->SetToDefaultValue();
}
template<class T> void Array(CDmxAttribute *a,FILE *out) {
 auto &values=a->GetArrayForEdit<T>();values.SetCount(7);
 int capacity=values.NumAllocated();a->SetToDefaultValue();
 CHECK(a->GetArrayCount()==0 && values.NumAllocated()==capacity);
 Record(a,nullptr,0,out);a->SetToDefaultValue();
}
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 for(int cycle=0;cycle<8;++cycle) {
  BeginDMXContext();auto *root=CreateDmxElement("defaults");auto *a=root->AddAttribute("value");
  a->SetToDefaultValue();CHECK(a->GetType()==AT_UNKNOWN);Record(a,nullptr,0,out);
  Scalar(a,root,out);CHECK(!a->GetValue<CDmxElement*>());
  Scalar(a,12345,out);Scalar(a,-123.25f,out);Scalar(a,true,out);
  a->SetValue("owned text");a->SetToDefaultValue();CHECK(!*a->GetValueString());Record(a,nullptr,0,out);
  unsigned char bytes[]={1,2,3,4,255};a->SetValue(bytes,sizeof(bytes));a->SetToDefaultValue();
  CHECK(a->GetValue<CUtlBinaryBlock>().Length()==0);Record(a,nullptr,0,out);
  DmeTime_t time;time.SetTenthsOfMS(9132);Scalar(a,time,out);
  Scalar(a,Color(1,2,3,4),out);Scalar(a,Vector2D(1,2),out);Scalar(a,Vector(1,2,3),out);
  Scalar(a,Vector4D(1,2,3,4),out);Scalar(a,QAngle(20,40,60),out);Scalar(a,Quaternion(1,2,3,4),out);
  VMatrix matrix;for(int row=0;row<4;++row)for(int col=0;col<4;++col)matrix[row][col]=float(1+row*4+col);
  Scalar(a,matrix,out);
  Array<CDmxElement*>(a,out);
  Array<int>(a,out);
  Array<float>(a,out);
  Array<bool>(a,out);
  Array<CUtlString>(a,out);
  Array<CUtlBinaryBlock>(a,out);
  Array<DmeTime_t>(a,out);
  Array<Color>(a,out);
  Array<Vector2D>(a,out);
  Array<Vector>(a,out);
  Array<Vector4D>(a,out);
  Array<QAngle>(a,out);
  Array<Quaternion>(a,out);
  Array<VMatrix>(a,out);
  auto &strings=a->GetArrayForEdit<CUtlString>();strings.AddToTail(CUtlString("owned"));
  a->SetToDefaultValue();CHECK(strings.Count()==0);
  auto &binary=a->GetArrayForEdit<CUtlBinaryBlock>();binary.SetCount(1);binary[0].Set(bytes,sizeof(bytes));
  a->SetToDefaultValue();CHECK(binary.Count()==0);
  CleanupDMX(root);EndDMXContext(cycle%2!=0);
 }
 CHECK(fclose(out)==0);puts("DMX defaults: 232 type cases, repeated reset, stable scalar storage and retained array capacity passed.");
}
