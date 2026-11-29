#include "materialsystem/imesh.h"
#include "particles/particles.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

class Probe : public CParticleOperatorInstance
{
public:
    using CParticleOperatorInstance::CheckForFastPath;
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    void Reset()
    {
        m_flOpStartFadeInTime=m_flOpEndFadeInTime=0;
        m_flOpStartFadeOutTime=m_flOpEndFadeOutTime=0;
        m_flOpFadeOscillatePeriod=m_flOpTimeOffsetMin=m_flOpTimeOffsetMax=0;
        m_nOpTimeOffsetSeed=m_nOpStrengthScaleSeed=m_nOpTimeScaleSeed=0;
        m_flOpStrengthMinScale=m_flOpStrengthMaxScale=m_flOpTimeScaleMin=m_flOpTimeScaleMax=1;
        m_nOpEndCapState=-1;m_bStrengthFastPath=false;
    }
};
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"fast path line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(int argc,char **argv)
{
    CHECK(argc==2);FILE *out=fopen(argv[1],"wb");CHECK(out);
    Probe p;
    float *settings[]={&p.m_flOpStartFadeInTime,&p.m_flOpEndFadeOutTime,&p.m_flOpStartFadeOutTime,
        &p.m_flOpTimeOffsetMin,&p.m_flOpTimeOffsetMax,&p.m_flOpTimeScaleMin,&p.m_flOpTimeScaleMax,
        &p.m_flOpStrengthMaxScale,&p.m_flOpStrengthMinScale};
    int records=0;
    for(int mask=0;mask<1024;++mask)
    {
        p.Reset();for(int i=0;i<9;++i)if(mask&(1<<i))*settings[i]=2;
        if(mask&512)p.m_nOpEndCapState=0;
        // These fields do not independently disable the shortcut in the
        // reference. Exercise nondefault values alongside every combination.
        p.m_flOpEndFadeInTime=17;p.m_flOpFadeOscillatePeriod=3;
        p.m_nOpTimeOffsetSeed=5;p.m_nOpStrengthScaleSeed=7;p.m_nOpTimeScaleSeed=11;
        p.CheckForFastPath();CHECK(p.m_bStrengthFastPath==(mask==0));
        unsigned char result=p.m_bStrengthFastPath;CHECK(fwrite(&result,1,1,out)==1);++records;
    }
    const float values[]={0.0f,-0.0f,1.0f,-1.0f,std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::denorm_min()};
    for(int i=0;i<9;++i)for(float value:values)
    {
        p.Reset();*settings[i]=value;p.m_bStrengthFastPath=true;p.CheckForFastPath();
        CHECK(p.m_bStrengthFastPath==(value==(i<5?0.0f:1.0f)));
        unsigned char result=p.m_bStrengthFastPath;CHECK(fwrite(&result,1,1,out)==1);++records;
    }
    const int states[]={-2,-1,0,1,2};
    for(int state:states)
    {
        p.Reset();p.m_nOpEndCapState=state;p.CheckForFastPath();CHECK(p.m_bStrengthFastPath==(state==-1));
        unsigned char result=p.m_bStrengthFastPath;CHECK(fwrite(&result,1,1,out)==1);++records;
    }
    CHECK(records==1101);CHECK(fclose(out)==0);puts("PASS: 1101 operator fast-path settings");
}
