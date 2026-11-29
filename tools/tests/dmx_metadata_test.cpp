#include "dmxloader/dmxattribute.h"
#include <cstdio>
#include <cstring>
int main(int argc,char **argv) {
 if(argc!=2)return 2;FILE *out=fopen(argv[1],"wb");if(!out)return 3;
 for(int t=0;t<AT_TYPE_COUNT;++t) {
  auto type=static_cast<DmAttributeType_t>(t);
  int values[2]={CDmxAttribute::AttributeDataSize(type),CDmxAttribute::ArrayAttributeBasicType(type)};
  char name[32]={};const char *text=CDmxAttribute::s_pAttributeTypeName[t];
  if(!text || strlen(text)>=sizeof(name))return 4;strcpy(name,text);
  printf("%d %d %d %s\n",t,values[0],values[1],name);
  if(fwrite(values,sizeof(values),1,out)!=1 || fwrite(name,sizeof(name),1,out)!=1)return 5;
  if(t>=AT_FIRST_ARRAY_TYPE && values[1]!=t-AT_FIRST_ARRAY_TYPE+AT_FIRST_VALUE_TYPE)return 6;
  if(t<AT_FIRST_ARRAY_TYPE && values[1]!=t)return 7;
 }
#ifdef DMX_SOURCE_TEST
 if(CDmxAttribute::AttributeDataSize(static_cast<DmAttributeType_t>(-1))!=0 || CDmxAttribute::AttributeDataSize(AT_TYPE_COUNT)!=0)return 8;
#endif
 return fclose(out)?9:0;
}
