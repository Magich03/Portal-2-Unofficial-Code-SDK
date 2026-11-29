#include "particles/particles.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>

template<class Tag, typename Tag::Type Member> struct MemberAccess
{ friend typename Tag::Type Access(Tag) { return Member; } };
struct Seed { using Type=int CParticleCollection::*; friend Type Access(Seed); };
template struct MemberAccess<Seed, &CParticleCollection::m_nRandomSeed>;
class Collection : public CParticleCollection { public: Collection() = default; };
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"random line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(int argc,char **argv)
{
    CHECK(argc==2);
    FILE *file=fopen(argv[1],"rb"); CHECK(file);
    float expected[MAX_RANDOM_FLOATS];
    CHECK(fread(expected,sizeof(float),MAX_RANDOM_FLOATS,file)==MAX_RANDOM_FLOATS);
    CHECK(fgetc(file)==EOF); fclose(file);
    CHECK(memcmp(expected,s_pRandomFloats,sizeof(expected))==0);
    unsigned cases=0;
    Collection collection;
    for(int seed : {-1,0,4095,4096,32767})
    {
        collection.*Access(Seed{})=seed;
        for(int sample=0;sample<8192;++sample)
        {
            const float unit=expected[(seed+sample)&4095];
            CHECK(collection.RandomFloat(sample,0.0f,1.0f)==unit);
            const float scaled=unit*10.0f-3.0f;
            CHECK(collection.RandomFloat(sample,-3.0f,7.0f)==scaled);
            const int integer=static_cast<int>(unit*11.0f)-3;
            CHECK(collection.RandomInt(sample,-3,7)==integer);
            ++cases;
        }
    }
    printf("4096 compiled samples exactly match both native tables; %u seeded float/int sampling cases passed\n",cases);
    return 0;
}
