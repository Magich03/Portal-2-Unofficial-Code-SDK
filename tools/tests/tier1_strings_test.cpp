#include "tier1/strtools.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <clocale>
#include <climits>
#include <initializer_list>
#define check(ok) do { if(!(ok)) { std::fprintf(stderr,"string assertion line %d\n",__LINE__); std::exit(2); } } while(0)
int main(int argc,char **argv)
{
    if(argc!=2)return 1; std::setlocale(LC_ALL,"C");
    FILE *out=std::fopen(argv[1],"wb");if(!out)return 1;
    for(int a=0;a<256;++a)for(int b=0;b<256;++b)
    {
        char left[]={char(a),'x',0},right[]={char(b),'X',0};
        float result[]={float(V_strcmp(left,right)),float(V_stricmp(left,right)),
            float(V_strcasecmp(left,right)),float(V_strncasecmp(left,right,1)),
            float(V_strnicmp(left,right,2)),float(V_strncmp(left,right,2))};
        check(V_strncasecmp(left,right,0)==0);check(V_strnicmp(left,right,0)==0);
        if(a==b)check(result[1]==0 && result[2]==0 && result[3]==0 && result[4]==0);
        check(std::fwrite(result,sizeof(result),1,out)==1);
    }
    for(int count : { -1, INT_MIN })
    {
        check(V_strncmp("a","z",count)==0);
        check(V_strncasecmp("a","z",count)==0);
        check(V_strnicmp("a","z",count)==0);
    }
    // Exercise the native memory entry points with overlap and guard regions.
    for(int count=0;count<=64;++count)
    {
        unsigned char expected[96],actual[96];
        for(int i=0;i<96;++i)expected[i]=actual[i]=static_cast<unsigned char>(i);
        std::memmove(expected+7,expected+3,count);V_memmove(actual+7,actual+3,count);
        check(std::memcmp(expected,actual,96)==0);
        std::memmove(expected+3,expected+7,count);V_memmove(actual+3,actual+7,count);
        check(std::memcmp(expected,actual,96)==0);
        V_memset(actual+5,0x81,count);std::memset(expected+5,0x81,count);check(V_memcmp(expected,actual,96)==0);
        V_memcpy(actual,expected,96);check(V_memcmp(expected,actual,96)==0);
    }
    check(std::fclose(out)==0);
    std::puts("65536 byte-pair comparisons and memory overlap/guard checks passed");
}
