#include "tier1/utlstring.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#define check(ok) do { if(!(ok)) { std::fprintf(stderr,"utlstring assertion line %d\n",__LINE__); std::exit(2); } } while(0)
static FILE *output;
static void emit(const CUtlString &actual,const std::string &expected,int storedLength=-1)
{
    check(actual.Length()==(storedLength<0?int(expected.size()):storedLength));check(std::strcmp(actual.Get(),expected.c_str())==0);
    check(expected.size()<128);
    float record[129]={};record[0]=float(actual.Length());
    for(int i=0;i<int(expected.size());++i)record[i+1]=static_cast<unsigned char>(actual.Get()[i]);
    check(std::fwrite(record,sizeof(record),1,output)==1);
}
int main(int argc,char **argv)
{
    if(argc!=2)return 1;output=std::fopen(argv[1],"wb");if(!output)return 1;
    for(int length=1;length<=64;++length)
    {
        std::string word;for(int n=0;n<length;++n)word+=char('a'+n%26);
        CUtlString base(word.c_str());emit(base,word);
        CUtlString copy(base);emit(copy,word);
        CUtlString assigned("discard");assigned=base;emit(assigned,word);
        CUtlString direct;direct.SetDirect(word.data(),length/2);emit(direct,word.substr(0,length/2),length/2>0?length/2-1:0);
        copy+='!';emit(copy,word+"!");check(base==word.c_str());
        copy+="suffix";emit(copy,word+"!suffix");
        copy+=-length;emit(copy,word+"!suffix"+std::to_string(-length));
        CUtlString formatted;int written=formatted.Format("%s:%d",word.c_str(),length);
        std::string expected=word+":"+std::to_string(length);check(written==expected.size());emit(formatted,expected);
        emit(base.Slice(1,length),word.substr(1));
        emit(base.Left(length/2),word.substr(0,length/2));
        const int right=(length+1)/2;// Native Slice wraps negative indices modulo length; Right(length) is empty.
        emit(base.Right(right),right==length?std::string():word.substr(length-right));
        expected=word;for(char &c:expected)if(c=='a')c='Z';emit(base.Replace('a','Z'),expected);
        assigned.Clear();check(assigned.IsEmpty());assigned=word.c_str();assigned.Purge();check(assigned.IsEmpty());
        CUtlString slash("folder/");slash.StripTrailingSlash();check(slash=="folder");
    }
    check(std::fclose(output)==0);std::puts("768 string object results and independent copy/clear/purge checks passed");
}
