#include "dmxloader/dmxelement.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d failed\n",__LINE__);exit(10);}}while(0)
struct Values {int integer;short narrow;char tiny;bool enabled;float scalar;Vector vector;int array[3];float lanes[4];unsigned flags;char label[12];};
struct Data {Values values;CUtlString text;};
#define FIELD(name,def,type,member,size) {name,def,type,int(offsetof(Data,values)+offsetof(Values,member)),size,NO_BIT_OFFSET,NOT_A_BITFIELD,nullptr,nullptr,nullptr,0}
static const DmxElementUnpackStructure_t fields[]={
 FIELD("integer","13",AT_INT,integer,4), FIELD("narrow","21",AT_INT,narrow,2),FIELD("tiny","7",AT_INT,tiny,1),
 FIELD("enabled","1",AT_BOOL,enabled,1), FIELD("scalar","2.5",AT_FLOAT,scalar,4),FIELD("vector","1 2 3",AT_VECTOR3,vector,12),
 {"array","9",AT_INT_ARRAY,int(offsetof(Data,values)+offsetof(Values,array)),4,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,3},
 FIELD("lanes","3.5",AT_FLOAT,lanes,16),
 {"flags","-3",AT_INT,int(offsetof(Data,values)+offsetof(Values,flags)),5,3,BITFIELD_TYPE_INT,nullptr,nullptr,nullptr,0},
 FIELD("label","default label",AT_STRING,label,12),
 {"text","default dynamic",AT_STRING,int(offsetof(Data,text)),UTL_STRING_SIZE,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0},
 {nullptr,nullptr,AT_UNKNOWN,0,0,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0}
};

struct Nested {int value;float lanes[2][4];};
struct Parent {int top;Nested nested;};
static const DmxElementUnpackStructure_t nestedFields[]={
 {"value","3",AT_INT,int(offsetof(Nested,value)),4,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0},
 {"lanes","2.5",AT_FLOAT_ARRAY,int(offsetof(Nested,lanes)),16,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,2},
 {nullptr,nullptr,AT_UNKNOWN,0,0,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0}
};
static const DmxElementUnpackStructure_t parentFields[]={
 {"top","5",AT_INT,int(offsetof(Parent,top)),4,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0},
 {"nested","",AT_TYPE_COUNT,int(offsetof(Parent,nested)),sizeof(Nested),-1,BITFIELD_TYPE_NONE,nullptr,"Nested",nestedFields,0},
 {nullptr,nullptr,AT_UNKNOWN,0,0,-1,BITFIELD_TYPE_NONE,nullptr,nullptr,nullptr,0}
};
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");CHECK(out);CHECK(sizeof(Values)==68);
 for(int mode=0;mode<3;++mode)for(int seed=0;seed<8;++seed) {
  BeginDMXContext();auto *root=CreateDmxElement("structure");
  if(mode==0) {
   root->SetValue("integer",seed*37);root->SetValue("narrow",seed*3);root->SetValue("tiny",seed+1);root->SetValue("enabled",seed%2!=0);
   root->SetValue("scalar",float(seed)*0.5f);root->SetValue("vector",Vector(seed,seed+1,seed+2));root->SetValue("lanes",float(seed)+0.25f);
   auto &array=root->AddAttribute("array")->GetArrayForEdit<int>();array.AddToTail(seed);array.AddToTail(seed+1);
   root->SetValue("flags",-seed);root->SetValue("label","a longer label than fits");root->SetValue("text","dynamic text");
  } else if(mode==2) {root->SetValue("integer","wrong type");root->SetValue("label",42);}
  Data data{};data.values.integer=-99;data.values.flags=0xa5a5a5a5u;strcpy(data.values.label,"retained");data.text="old";
  root->UnpackIntoStructure(&data,fields);
  if(mode==0)CHECK(data.values.array[2]==9);
  if(mode==2)CHECK(data.values.integer==-99 && !strcmp(data.values.label,"retained"));
  unsigned char record[128]={};memcpy(record,&data.values,68);strncpy(reinterpret_cast<char*>(record+68),data.text.String(),31);
  auto *packed=CreateDmxElement("packed");packed->SetValue("integer",777);packed->AddAttributesFromStructure(&data,fields);
  CHECK(packed->GetValue<int>("integer")==777);
  int checks[6]={packed->GetValue<int>("integer"),packed->GetValue<int>("narrow"),packed->GetValue<int>("tiny"),packed->GetValue<int>("flags"),packed->GetArray<int>("array").Count(),packed->AttributeCount()};
  memcpy(record+100,checks,sizeof(checks));CHECK(!strcmp(packed->GetValueString("text"),data.text.String()));
  CHECK(fwrite(record,sizeof(record),1,out)==1);CleanupDMX(packed);CleanupDMX(root);EndDMXContext(true);
 }

 for(int seed=0;seed<8;++seed) {
  BeginDMXContext();auto *root=CreateDmxElement("root");root->SetValue("top",seed+10);root->SetValue("value",seed+20);
  auto &lanes=root->AddAttribute("lanes")->GetArrayForEdit<float>();lanes.AddToTail(seed+0.5f);lanes.AddToTail(seed+1.5f);
  auto *decoy=CreateDmxElement("Nested");decoy->SetValue("value",999);root->SetValue("nested",decoy);
  Parent data{};root->UnpackIntoStructure(&data,parentFields);
  CHECK(data.nested.value==seed+20); // Reference unpack reads parent fields recursively.
  for(int i=0;i<2;++i)for(int lane=0;lane<4;++lane)CHECK(data.nested.lanes[i][lane]==seed+i+0.5f);
  auto *packed=CreateDmxElement("packed");packed->AddAttributesFromStructure(&data,parentFields);
  auto *child=packed->GetValue<CDmxElement*>("nested");CHECK(child && !strcmp(child->GetTypeString(),"Nested"));
  CHECK(child->GetValue<int>("value")==data.nested.value);CHECK(!packed->HasAttribute("value"));
  const auto &values=child->GetArray<float>("lanes");CHECK(values.Count()==2 && values[0]==data.nested.lanes[0][0] && values[1]==data.nested.lanes[1][0]);
  unsigned char record[64]={};memcpy(record,&data,sizeof(data));int counts[2]={packed->AttributeCount(),child->AttributeCount()};memcpy(record+40,counts,8);memcpy(record+48,values.Base(),8);
  CHECK(fwrite(record,sizeof(record),1,out)==1);
#ifdef DMX_SOURCE_TEST
  // Short float arrays formerly read past their allocation during replication.
  lanes.SetCount(1);lanes[0]=seed+0.5f;Parent shortData{};root->UnpackIntoStructure(&shortData,parentFields);
  for(int lane=0;lane<4;++lane){CHECK(shortData.nested.lanes[0][lane]==seed+0.5f);CHECK(shortData.nested.lanes[1][lane]==2.5f);}
  root->RemoveAttribute("lanes");root->UnpackIntoStructure(&shortData,parentFields);
  for(int i=0;i<2;++i)for(int lane=0;lane<4;++lane)CHECK(shortData.nested.lanes[i][lane]==2.5f);
#endif
  CleanupDMX(root);CleanupDMX(packed);EndDMXContext(true);
 }
 CHECK(!fclose(out));puts("32 public structure conversions passed.");
}
