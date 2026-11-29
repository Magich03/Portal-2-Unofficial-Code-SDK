#include "particles/particles.h"
#include <cstdio>
#include <cmath>
#include <initializer_list>
class Collection : public CParticleCollection { public: Collection() = default; };
class Operator : public CParticleOperatorInstance
{
public:
    bool allow=true;
    uint32 GetWrittenAttributes() const override { return 0; }
    uint32 GetReadAttributes() const override { return 0; }
    bool ShouldRun(bool parent) const override { return allow && !parent; }
    Operator()
    {
        m_flOpStartFadeInTime=2; m_flOpEndFadeInTime=4;
        m_flOpStartFadeOutTime=6; m_flOpEndFadeOutTime=8;
        m_flOpFadeOscillatePeriod=0;
        m_flOpTimeOffsetMin=m_flOpTimeOffsetMax=0; m_nOpTimeOffsetSeed=0;
        m_nOpStrengthScaleSeed=0; m_flOpStrengthMinScale=m_flOpStrengthMaxScale=1;
        m_nOpTimeScaleSeed=0; m_flOpTimeScaleMin=m_flOpTimeScaleMax=1;
        m_bStrengthFastPath=false; m_nOpEndCapState=-1;
    }
};
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"timing line %d: %s\n",__LINE__,#x); return 1; } } while(0)
float Envelope(float time)
{
    if(time<2 || time>8) return 0;
    if(time<4) return (time-2)*0.5f;
    if(time>6) return (8-time)*0.5f;
    return 1;
}
int main()
{
    Collection collection; unsigned cases=0;
    for(float offset : {-16.0f,-1.0f,0.0f,1.0f,16.0f})
    for(float scale : {0.5f,1.0f,2.0f})
    for(float strengthScale : {-1.0f,0.0f,0.5f,1.0f,2.0f})
    for(int step=0;step<=80;++step)
    {
        Operator op;
        op.m_nOpTimeOffsetSeed=3; op.m_flOpTimeOffsetMin=op.m_flOpTimeOffsetMax=offset;
        op.m_nOpTimeScaleSeed=5; op.m_flOpTimeScaleMin=op.m_flOpTimeScaleMax=scale;
        op.m_nOpStrengthScaleSeed=7; op.m_flOpStrengthMinScale=op.m_flOpStrengthMaxScale=strengthScale;
        collection.m_flCurTime=step*0.125f;
        float time=collection.m_flCurTime+offset;
        if(time<0)time=0;
        if(time>2)time=2+(time-2)/scale;
        const float envelope=Envelope(time);
        const float expected=strengthScale<0?0:envelope*envelope*strengthScale;
        float result=-99;
        CHECK(collection.CheckIfOperatorShouldRun(&op,&result)==(expected>0));
        CHECK(std::fabs(result-expected)<0.000001f);
        ++cases;
    }
    for(int seed=1;seed<4096;seed+=17)
    {
        Operator op; op.m_nOpTimeOffsetSeed=seed;
        op.m_flOpTimeOffsetMin=-1;op.m_flOpTimeOffsetMax=1;
        collection.m_flCurTime=3;
        float result;
        const float expected=Envelope(2+2*s_pRandomFloats[seed]);
        CHECK(collection.CheckIfOperatorShouldRun(&op,&result)==(expected>0));
        CHECK(std::fabs(result-expected)<0.000001f);++cases;
    }
    for(int endCap : {-1,0,1,2}) for(bool inEndCap : {false,true})
    {
        Operator op;op.m_nOpEndCapState=endCap;collection.m_bInEndCap=inEndCap;collection.m_flCurTime=5;
        float result=-99;const bool expected=endCap==-1 || inEndCap==(endCap==1);
        CHECK(collection.CheckIfOperatorShouldRun(&op,&result)==expected);
        CHECK(result==(expected?1.0f:-99.0f));++cases;
    }
    collection.m_bInEndCap=false;
    for(bool fast : {false,true})
    {
        Operator op;op.m_bStrengthFastPath=fast;op.allow=false;float result=-99;
        CHECK(!collection.CheckIfOperatorShouldRun(&op,&result) && result==-99);
        op.allow=true;CHECK(!collection.CheckIfOperatorShouldRun(&op,&result,true) && result==-99);
        op.m_bStrengthFastPath=true;op.m_nOpEndCapState=1;
        CHECK(collection.CheckIfOperatorShouldRun(&op,&result) && result==1);++cases;
    }
    for(int step=0;step<64;++step)
    {
        Operator op;op.m_flOpStartFadeInTime=0;op.m_flOpEndFadeInTime=0.25f;
        op.m_flOpStartFadeOutTime=0.75f;op.m_flOpEndFadeOutTime=1;
        op.m_flOpFadeOscillatePeriod=2;op.m_nOpTimeOffsetSeed=1;
        op.m_flOpTimeOffsetMin=op.m_flOpTimeOffsetMax=100;
        collection.m_flCurTime=step*0.125f;
        const float phase=(step%16)/16.0f;
        const float expected=phase<0.25f?phase*4:phase>0.75f?(1-phase)*4:1;
        float result;CHECK(collection.CheckIfOperatorShouldRun(&op,&result)==(expected>0));
        CHECK(result==expected);++cases;
    }
    Operator tiny; tiny.m_nOpTimeScaleSeed=1;tiny.m_flOpTimeScaleMin=tiny.m_flOpTimeScaleMax=-1;
    collection.m_flCurTime=3;float result;
    CHECK(!collection.CheckIfOperatorShouldRun(&tiny,&result) && result==0);
    printf("%u operator timing/strength fixtures plus minimum-scale guard passed\n",cases);
    return 0;
}
