#include "tier1/utlbuffer.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#define check(ok) do { if(!(ok)) { std::fprintf(stderr,"buffer assertion line %d\n",__LINE__); std::exit(2); } } while(0)
int main(int argc,char **argv)
{
    if(argc!=2)return 1; FILE *out=std::fopen(argv[1],"wb"); if(!out)return 1;
    for(int text=0;text<2;++text) for(int length=1;length<=64;++length) for(int capacity=0;capacity<=66;++capacity)
    {
        const std::string word(length,char('a'+length%26));
        CUtlBuffer buffer(0,0,text?CUtlBuffer::TEXT_BUFFER:0);
        if(text)buffer.PutString(" \t");
        buffer.PutString(word.c_str());
        if(text)buffer.PutString(" ");
        buffer.PutString("next");
        char result[80];std::memset(result,0x5a,sizeof(result));
        buffer.GetString(result,capacity);
        const int copied=capacity==0?length:(length<capacity-1?length:capacity-1);
        check(std::strlen(result)==copied);
        check(std::memcmp(result,word.data(),copied)==0);
        for(int i=copied+1;i<80;++i)check(result[i]==0x5a);
        check(buffer.IsValid());
        for(unsigned char byte:result){float value=byte;check(std::fwrite(&value,4,1,out)==1);}
        float state[]={float(buffer.TellGet()),float(buffer.IsValid())};
        check(std::fwrite(state,sizeof(state),1,out)==1);
        char next[16];buffer.GetString(next,sizeof(next));check(std::strcmp(next,"next")==0);
        buffer.SeekGet(CUtlBuffer::SEEK_HEAD,0);
        char full[80];buffer.GetString(full);check(std::strcmp(full,word.c_str())==0);
    }
    for(int endian=0;endian<2;++endian)
    {
        CUtlBuffer buffer;buffer.SetBigEndian(endian!=0);
        for(int i=0;i<1000;++i){buffer.PutInt(i*97-30000);buffer.PutFloat(i*0.25f);}
        for(int i=0;i<1000;++i){check(buffer.GetInt()==i*97-30000);check(buffer.GetFloat()==i*0.25f);}
        check(buffer.IsValid());check(buffer.GetBytesRemaining()==0);
        buffer.GetInt();check(!buffer.IsValid());
        buffer.SeekGet(CUtlBuffer::SEEK_HEAD,0);check(buffer.IsValid());check(buffer.GetInt()==-30000);
    }
#ifdef PORTAL2_SOURCE_CANDIDATE
    // A missing token must terminate even when the last window is token-sized.
    for(int length=0;length<=64;++length)for(int tokenSize=1;tokenSize<=8;++tokenSize) {
        const std::string token(tokenSize,'b');
        const std::string absent(length,'a');
        CUtlBuffer missing(absent.data(),length,CUtlBuffer::READ_ONLY|CUtlBuffer::TEXT_BUFFER);
        check(!missing.GetToken(token.c_str()));check(missing.TellGet()==0);
        const std::string present=absent+token;
        CUtlBuffer found(present.data(),int(present.size()),CUtlBuffer::READ_ONLY|CUtlBuffer::TEXT_BUFFER);
        check(found.GetToken(token.c_str()));check(found.TellGet()==int(present.size()));
    }
#endif
    check(std::fclose(out)==0);
    std::puts("8576 string truncation cases and endian/growth/overflow/seek checks passed");
}
