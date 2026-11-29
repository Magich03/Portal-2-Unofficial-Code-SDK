
#include "tier1/utlsymbol.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#define check(x) do {if(!(x)){fprintf(stderr,"symbol assertion %d\n",__LINE__);exit(2);}}while(0)
class Table : public CUtlSymbolTable {
public:
 Table(int grow,bool insensitive):CUtlSymbolTable(grow,0,insensitive){}
 void Record(FILE*out,CUtlSymbol id){const CStringPoolIndex&index=m_Lookup[(UtlSymId_t)id];StringPool_t*pool=m_StringPools[index.m_iPool];unsigned short hash;memcpy(&hash,pool->m_Data+index.m_iOffset,2);
 float values[]={float(GetNumStrings()),float((UtlSymId_t)id),float(m_StringPools.Count()),float(pool->m_SpaceUsed),float(hash),float(index.m_iPool),float(index.m_iOffset),float(pool->m_TotalLen)};check(fwrite(values,4,8,out)==8);}
};
int main(int argc,char**argv){
 if(argc!=2)return 1;FILE*out=fopen(argv[1],"wb");if(!out)return 1;
 for(int insensitive=0;insensitive<2;++insensitive)for(int grow: {0,1,17}){
  Table table(grow,insensitive!=0);
  for(int round=0;round<2;++round){
   check(!table.Find(nullptr).IsValid()&&!table.AddString(nullptr).IsValid());check(strcmp(table.String(CUtlSymbol()),"")==0);
   std::vector<std::string> strings;std::vector<const char*> stable;std::vector<CUtlSymbol> ids;
   int expectedCount=0;
   for(int i=0;i<1024;++i){
    char prefix[40];sprintf(prefix,"name_%d_%d_",round,i);std::string value=prefix;for(int j=0;j<(i*37)%130;++j)value+=char('a'+(i+j*7)%26);
    strings.push_back(value);check(!table.Find(value.c_str()).IsValid());CUtlSymbol id=table.AddString(value.c_str());ids.push_back(id);++expectedCount;
    check(id.IsValid()&&table.Find(value.c_str())==id&&table.AddString(value.c_str())==id);stable.push_back(table.String(id));check(strcmp(stable.back(),value.c_str())==0);
    if(i%8==0){std::string upper=value;for(char&c:upper)if(c>='a'&&c<='z')c-=32;CUtlSymbol alternate=table.AddString(upper.c_str());if(insensitive)check(alternate==id);else{check(!(alternate==id));++expectedCount;}}
    check(table.GetNumStrings()==expectedCount);table.Record(out,id);
   }
   for(int i=0;i<1024;++i){check(table.Find(strings[i].c_str())==ids[i]);check(table.String(ids[i])==stable[i]);check(strcmp(stable[i],strings[i].c_str())==0);}
   std::string large(10000,'z');CUtlSymbol big=table.AddString(large.c_str());check(strcmp(table.String(big),large.c_str())==0);check(table.Find(large.c_str())==big);
   CUtlSymbol empty=table.AddString("");check(empty.IsValid()&&strcmp(table.String(empty),"")==0);
   table.RemoveAll();check(table.GetNumStrings()==0&&!table.Find(strings[0].c_str()).IsValid());
  }
 }
 CUtlSymbol a("native-global"),b("native-global"),c("Native-global");check(a==b&&!(a==c)&&a=="native-global");check(strcmp(a.String(),"native-global")==0);
 fclose(out);return 0;
}
