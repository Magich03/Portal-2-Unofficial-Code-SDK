#include "mathlib/mathlib.h"
#include "mathlib/IceKey.h"
#include <cstdio>
#include <cstring>
#include <cmath>

// Reference archive uses tier1's memcpy entry point. Its behavior is supplied
// by the CRT in this isolated test; no game/tier1 implementation is substituted.
void _V_memcpy(void *destination,const void *source,int bytes)
{
    std::memcpy(destination,source,static_cast<size_t>(bytes));
}

static unsigned state=4711;
static float Random() { state=state*1664525u+1013904223u; return (float(state>>16)-32768)/32768; }
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out) return 1;
    Quaternion result;
    QuaternionAverageExponential(result,0,nullptr,nullptr);
    if(std::memcmp(&result,&quat_identity,sizeof(result))) return 2;
    for(int i=0;i<5000;++i)
    {
        Quaternion inputs[5];float weights[5];
        for(int j=0;j<5;++j)
        {
            inputs[j].Init(Random(),Random(),Random(),Random());
            const float length=sqrtf(inputs[j].x*inputs[j].x+inputs[j].y*inputs[j].y+inputs[j].z*inputs[j].z+inputs[j].w*inputs[j].w);
            for(int k=0;k<4;++k) inputs[j][k]/=length;
            weights[j]=std::fabs(Random());
        }
        const int count=1+i%5;
        QuaternionAverageExponential(result,count,inputs,i%2?weights:nullptr);
        float norm=0;for(int k=0;k<4;++k)norm+=result[k]*result[k];
        if(std::fabs(norm-1)>1e-5) return 3;
        if(count==1 && std::memcmp(&result,inputs,sizeof(result))) return 4;
        Quaternion logarithm,recovered;
        QuaternionLn(inputs[0],logarithm);QuaternionExp(logarithm,recovered);
        for(int k=0;k<4;++k) if(std::fabs(inputs[0][k]-recovered[k])>2e-5) return 5;
        if(out&&(std::fwrite(&result,sizeof(result),1,out)!=1||std::fwrite(&logarithm,sizeof(logarithm),1,out)!=1||std::fwrite(&recovered,sizeof(recovered),1,out)!=1))return 6;
    }
    const unsigned char key[8]={1,17,33,49,65,81,97,113};
    IceKey cipher(0);cipher.set(key);
    for(int size=0;size<64;++size)
    {
        unsigned char plain[72],encoded[72];
        for(int i=0;i<72;++i) plain[i]=encoded[i]=static_cast<unsigned char>(i*13+size);
        for(int i=0;i+8<=size;i+=8) cipher.encrypt(plain+i,encoded+i);
        DecodeICE(encoded,size,key);
        if(std::memcmp(encoded,plain,sizeof(plain)))return 7;
        DecodeICE(encoded,size,nullptr);
        if(std::memcmp(encoded,plain,sizeof(plain)))return 8;
    }
    if(out&&std::fclose(out))return 9;
    std::puts("Quaternion averaging/log/exp: 5000 cases; ICE decode: 64 lengths with tail guards passed.");
    return 0;
}
