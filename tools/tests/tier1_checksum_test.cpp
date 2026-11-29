#include "tier1/checksum_crc.h"
#include "tier1/checksum_md5.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define check(ok) do { if(!(ok)) { std::fprintf(stderr,"checksum assertion line %d\n",__LINE__); std::exit(2); } } while(0)
static unsigned crc(const unsigned char *data,int size)
{
    unsigned value=0xffffffffu;
    for(int i=0;i<size;++i){value^=data[i];for(int bit=0;bit<8;++bit)value=(value>>1)^((value&1)?0xedb88320u:0);}
    return value^0xffffffffu;
}
int main(int argc,char **argv)
{
    if(argc!=2)return 1;FILE *out=std::fopen(argv[1],"wb");if(!out)return 1;
    unsigned char data[1030];unsigned random=9876;
    for(auto &byte:data){random=random*1664525u+1013904223u;byte=static_cast<unsigned char>(random>>24);}
    const char *known[]={"","abc"};const char *hash[]={"d41d8cd98f00b204e9800998ecf8427e","900150983cd24fb0d6963f7d28e17f72"};
    for(int i=0;i<2;++i){MD5Context_t context;unsigned char digest[16];MD5Init(&context);MD5Update(&context,reinterpret_cast<const unsigned char *>(known[i]),unsigned(std::strlen(known[i])));MD5Final(digest,&context);check(std::strcmp(MD5_Print(digest,16),hash[i])==0);}
    check(CRC32_ProcessSingleBuffer("123456789",9)==0xcbf43926u);
    for(int size=0;size<1024;++size)for(int offset=0;offset<4;++offset)
    {
        const unsigned char *input=data+offset;
        CRC32_t whole=CRC32_ProcessSingleBuffer(input,size),incremental;
        check(whole==crc(input,size));CRC32_Init(&incremental);
        MD5Context_t all,parts;unsigned char digest[16],split[16];MD5Init(&all);MD5Init(&parts);MD5Update(&all,input,size);
        for(int pos=0;pos<size;){int n=(pos%71)+1;if(n>size-pos)n=size-pos;CRC32_ProcessBuffer(&incremental,input+pos,n);MD5Update(&parts,input+pos,n);pos+=n;}
        CRC32_Final(&incremental);check(whole==incremental);MD5Final(digest,&all);MD5Final(split,&parts);check(std::memcmp(digest,split,16)==0);
        unsigned seed=size*4+offset;unsigned pseudo=MD5_PseudoRandom(seed);
        MD5Init(&all);MD5Update(&all,reinterpret_cast<unsigned char *>(&seed),4);MD5Final(split,&all);unsigned expected;std::memcpy(&expected,split+6,4);check(pseudo==expected);
        unsigned table=CRC32_GetTableEntry(seed);
        unsigned expectedTable=seed&255;for(int bit=0;bit<8;++bit)expectedTable=(expectedTable>>1)^((expectedTable&1)?0xedb88320u:0);check(table==expectedTable);
        unsigned char bytes[28];std::memcpy(bytes,&whole,4);std::memcpy(bytes+4,digest,16);std::memcpy(bytes+20,&pseudo,4);std::memcpy(bytes+24,&table,4);
        for(unsigned char byte:bytes){float value=byte;check(std::fwrite(&value,4,1,out)==1);}
    }
    check(std::fclose(out)==0);std::puts("4096 checksum/alignment cases, known vectors and incremental splits passed");
}
