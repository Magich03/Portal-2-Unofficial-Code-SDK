#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cfloat>

static void ApplySimpleFade(CParticleCollection *particles,float duration,bool fadeOut)
{
    const fltx4 fade=ReplicateX4(duration);
    const fltx4 start=ReplicateX4(1.0f-duration);
    for(int first=0;first<particles->m_nActiveParticles;first+=4)
    {
        fltx4 age=MulSIMD(SubSIMD(particles->m_fl4CurTime,
            LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first))),
            ReciprocalEstSIMD(LoadAlignedSIMD(particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first))));
        if(!fadeOut)age=MaxSIMD(Four_Zeros,MinSIMD(Four_Ones,age));
        const fltx4 mask=fadeOut?CmpLtSIMD(start,age):CmpLtSIMD(age,fade);
        if(!IsAnyNegative(mask))continue;
        const fltx4 fraction=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,
            MulSIMD(SubSIMD(age,fadeOut?start:Four_Zeros),ReciprocalEstSIMD(fade))));
        const fltx4 squared=MulSIMD(fraction,fraction);
        const fltx4 spline=SubSIMD(MulSIMD(squared,ReplicateX4(3)),
            MulSIMD(MulSIMD(fraction,ReplicateX4(2)),squared));
        float *alpha=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_ALPHA,first);
        const fltx4 previous=LoadAlignedSIMD(alpha);
        fltx4 value=MulSIMD(fadeOut?SubSIMD(Four_Ones,spline):spline,
            LoadAlignedSIMD(particles->GetInitialFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,first)));
        if(fadeOut)value=MinSIMD(value,previous);
        else value=AddSIMD(value,Four_Zeros);
        StoreAlignedSIMD(alpha,MaskedAssign(mask,value,previous));
    }
}

class C_OP_FadeAndKill final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_FadeAndKill);
    float m_flStartFadeInTime,m_flEndFadeInTime,m_flStartFadeOutTime,m_flEndFadeOutTime,m_flStartAlpha,m_flEndAlpha;
public:
    uint32 GetWrittenAttributes() const override {return 0x80;}
    uint32 GetReadAttributes() const override {return 0x102;}
    uint32 GetReadInitialAttributes() const override {return 0x80;}
    uint32 GetFilter() const override {return 0x44;}
    void InitParams(CParticleSystemDefinition *) override
    {
        if(m_flEndFadeInTime<m_flStartFadeInTime)m_flEndFadeInTime=m_flStartFadeInTime;
        if(m_flEndFadeOutTime<m_flStartFadeOutTime)m_flEndFadeOutTime=m_flStartFadeOutTime;
        if(m_flStartFadeOutTime<m_flStartFadeInTime)V_swap(m_flStartFadeOutTime,m_flStartFadeInTime);
        if(m_flEndFadeOutTime<m_flEndFadeInTime)V_swap(m_flEndFadeOutTime,m_flEndFadeInTime);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        const fltx4 starts[]={ReplicateX4(m_flStartFadeInTime),ReplicateX4(m_flStartFadeOutTime)};
        const fltx4 ends[]={ReplicateX4(m_flEndFadeInTime),ReplicateX4(m_flEndFadeOutTime)};
        const fltx4 inverse[]={ReciprocalEstSIMD(SubSIMD(ends[0],starts[0])),ReciprocalEstSIMD(SubSIMD(ends[1],starts[1]))};
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            const fltx4 elapsed=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            const fltx4 dead=CmpLeSIMD(life,elapsed);
            const fltx4 age=MulSIMD(ReciprocalEstSIMD(life),elapsed);
            const fltx4 initial=LoadAlignedSIMD(p->GetInitialFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,first));
            float *alpha=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_ALPHA,first);
            fltx4 current=LoadAlignedSIMD(alpha);
            for(int fade=0;fade<2;++fade)
            {
                const fltx4 mask=AndNotSIMD(dead,AndSIMD(CmpLeSIMD(starts[fade],age),CmpLtSIMD(age,ends[fade])));
                if(!IsAnyNegative(mask))continue;
                const fltx4 t=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,MulSIMD(SubSIMD(age,starts[fade]),inverse[fade])));
                const fltx4 curve=SubSIMD(MulSIMD(MulSIMD(t,t),ReplicateX4(3)),MulSIMD(MulSIMD(MulSIMD(t,ReplicateX4(2)),t),t));
                const fltx4 from=fade?initial:MulSIMD(initial,ReplicateX4(m_flStartAlpha));
                const fltx4 to=fade?MulSIMD(initial,ReplicateX4(m_flEndAlpha)):initial;
                current=MaskedAssign(mask,AddSIMD(MulSIMD(curve,SubSIMD(to,from)),from),current);
            }
            StoreAlignedSIMD(alpha,current);
            for(int lane=0;lane<4;++lane)if(SubFloat(life,lane)<=SubFloat(elapsed,lane))p->KillParticle(first+lane);
        }
    }
};
static_assert(sizeof(C_OP_FadeAndKill)==112,"Native Windows x86 fade and decay layout");
DEFINE_PARTICLE_OPERATOR(C_OP_FadeAndKill,"Alpha Fade and Decay",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_FadeAndKill)
    DMXELEMENT_UNPACK_FIELD("start_alpha","1",float,m_flStartAlpha)
    DMXELEMENT_UNPACK_FIELD("end_alpha","0",float,m_flEndAlpha)
    DMXELEMENT_UNPACK_FIELD("start_fade_in_time","0",float,m_flStartFadeInTime)
    DMXELEMENT_UNPACK_FIELD("end_fade_in_time","0.5",float,m_flEndFadeInTime)
    DMXELEMENT_UNPACK_FIELD("start_fade_out_time","0.5",float,m_flStartFadeOutTime)
    DMXELEMENT_UNPACK_FIELD("end_fade_out_time","1",float,m_flEndFadeOutTime)
END_PARTICLE_OPERATOR_UNPACK(C_OP_FadeAndKill)

class C_OP_FadeAndKillForTracers final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_FadeAndKillForTracers);
    float m_flStartFadeInTime,m_flEndFadeInTime,m_flStartFadeOutTime,m_flEndFadeOutTime,m_flStartAlpha,m_flEndAlpha;
public:
    uint32 GetWrittenAttributes() const override {return 0x481;}
    uint32 GetReadAttributes() const override {return 0x507;}
    uint32 GetReadInitialAttributes() const override {return 0x80;}
    uint32 GetFilter() const override {return 0x44;}
    void InitParams(CParticleSystemDefinition *) override
    {
        if(m_flEndFadeInTime<m_flStartFadeInTime)m_flEndFadeInTime=m_flStartFadeInTime;
        if(m_flEndFadeOutTime<m_flStartFadeOutTime)m_flEndFadeOutTime=m_flStartFadeOutTime;
        if(m_flStartFadeOutTime<m_flStartFadeInTime)V_swap(m_flStartFadeOutTime,m_flStartFadeInTime);
        if(m_flEndFadeOutTime<m_flEndFadeInTime)V_swap(m_flEndFadeOutTime,m_flEndFadeInTime);
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        const fltx4 starts[]={ReplicateX4(m_flStartFadeInTime),ReplicateX4(m_flStartFadeOutTime)};
        const fltx4 ends[]={ReplicateX4(m_flEndFadeInTime),ReplicateX4(m_flEndFadeOutTime)};
        const fltx4 inverse[]={ReciprocalEstSIMD(SubSIMD(ends[0],starts[0])),ReciprocalEstSIMD(SubSIMD(ends[1],starts[1]))};
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            const fltx4 elapsed=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            const fltx4 dead=CmpLeSIMD(life,elapsed);
            const fltx4 age=MulSIMD(ReciprocalEstSIMD(life),elapsed);
            const fltx4 initial=LoadAlignedSIMD(p->GetInitialFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,first));
            float *alpha=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_ALPHA,first);
            fltx4 current=LoadAlignedSIMD(alpha);
            for(int fade=0;fade<2;++fade)
            {
                const fltx4 mask=AndNotSIMD(dead,AndSIMD(CmpLeSIMD(starts[fade],age),CmpLtSIMD(age,ends[fade])));
                if(!IsAnyNegative(mask))continue;
                const fltx4 t=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,MulSIMD(SubSIMD(age,starts[fade]),inverse[fade])));
                const fltx4 curve=SubSIMD(MulSIMD(MulSIMD(t,t),ReplicateX4(3)),MulSIMD(MulSIMD(MulSIMD(t,ReplicateX4(2)),t),t));
                const fltx4 from=fade?initial:MulSIMD(initial,ReplicateX4(m_flStartAlpha));
                const fltx4 to=fade?MulSIMD(initial,ReplicateX4(m_flEndAlpha)):initial;
                current=MaskedAssign(mask,AddSIMD(MulSIMD(curve,SubSIMD(to,from)),from),current);
            }
            StoreAlignedSIMD(alpha,current);
            if(IsAnyNegative(dead))
            {
                const float previousTime=p->m_flCurTime-p->m_flDt;
                for(int lane=0;lane<4;++lane)
                {
                    const float lifetime=SubFloat(life,lane),now=SubFloat(elapsed,lane);
                    const float previousAge=previousTime-*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first+lane);
                    if(lifetime<=now&&previousAge<lifetime)
                    {
                        const float fraction=(lifetime-previousAge)/p->m_flDt;
                        // Native reloads the base attribute pointers for every block.
                        // Lifetime/kill indices advance; these writes target the first four lanes.
                        float *position=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,lane);
                        const float *previous=p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,lane);
                        for(int axis=0;axis<3;++axis)position[axis*4]=(position[axis*4]-previous[axis*4])*fraction+previous[axis*4];
                        *p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_TRAIL_LENGTH,lane)*=fraction;
                    }
                    if(lifetime<=now&&lifetime<=previousAge)p->KillParticle(first+lane);
                }
            }
        }
    }
};
static_assert(sizeof(C_OP_FadeAndKillForTracers)==112,"Native Windows x86 fade and decay layout");
DEFINE_PARTICLE_OPERATOR(C_OP_FadeAndKillForTracers,"Alpha Fade and Decay for Tracers",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_FadeAndKillForTracers)
    DMXELEMENT_UNPACK_FIELD("start_alpha","1",float,m_flStartAlpha)
    DMXELEMENT_UNPACK_FIELD("end_alpha","0",float,m_flEndAlpha)
    DMXELEMENT_UNPACK_FIELD("start_fade_in_time","0",float,m_flStartFadeInTime)
    DMXELEMENT_UNPACK_FIELD("end_fade_in_time","0.5",float,m_flEndFadeInTime)
    DMXELEMENT_UNPACK_FIELD("start_fade_out_time","0.5",float,m_flStartFadeOutTime)
    DMXELEMENT_UNPACK_FIELD("end_fade_out_time","1",float,m_flEndFadeOutTime)
END_PARTICLE_OPERATOR_UNPACK(C_OP_FadeAndKillForTracers)

class C_OP_FadeIn final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_FadeIn);
    float m_flFadeInTimeMin,m_flFadeInTimeMax,m_flFadeInTimeExp;
    bool m_bProportional;
public:
    uint32 GetWrittenAttributes() const override {return 0x80;}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint32 GetReadInitialAttributes() const override {return 0x80;}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            fltx4 duration=ReplicateX4(m_flFadeInTimeMin);
            if(m_flFadeInTimeMin!=m_flFadeInTimeMax)
            {
                FourInts ids;
                for(int lane=0;lane<4;++lane)ids.m_nValue[lane]=*p->GetIntAttributePtr(PARTICLE_ATTRIBUTE_PARTICLE_ID,first+lane);
                const fltx4 random=Pow_FixedPoint_Exponent_SIMD(p->RandomFloat(ids,p->OperatorRandomSampleOffset()),int(m_flFadeInTimeExp*4));
                duration=AddSIMD(MulSIMD(random,ReplicateX4(m_flFadeInTimeMax-m_flFadeInTimeMin)),duration);
            }
            fltx4 age=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
            if(m_bProportional)
                age=MaxSIMD(Four_Zeros,MinSIMD(Four_Ones,MulSIMD(age,ReciprocalEstSIMD(LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first))))));
            const fltx4 mask=CmpLtSIMD(age,duration);
            if(!IsAnyNegative(mask))continue;
            const fltx4 t=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,MulSIMD(SubSIMD(age,Four_Zeros),ReciprocalEstSIMD(duration))));
            const fltx4 curve=SubSIMD(MulSIMD(MulSIMD(t,t),ReplicateX4(3)),MulSIMD(MulSIMD(MulSIMD(t,ReplicateX4(2)),t),t));
            const fltx4 result=AddSIMD(MulSIMD(curve,LoadAlignedSIMD(p->GetInitialFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,first))),Four_Zeros);
            float *alpha=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_ALPHA,first);
            StoreAlignedSIMD(alpha,MaskedAssign(mask,result,LoadAlignedSIMD(alpha)));
        }
    }
};
static_assert(sizeof(C_OP_FadeIn)==104,"Native Windows x86 random fade-in layout");
DEFINE_PARTICLE_OPERATOR(C_OP_FadeIn,"Alpha Fade In Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_FadeIn)
    DMXELEMENT_UNPACK_FIELD("fade in time min",".25",float,m_flFadeInTimeMin)
    DMXELEMENT_UNPACK_FIELD("fade in time max",".25",float,m_flFadeInTimeMax)
    DMXELEMENT_UNPACK_FIELD("fade in time exponent","1",float,m_flFadeInTimeExp)
    DMXELEMENT_UNPACK_FIELD("proportional 0/1","1",bool,m_bProportional)
END_PARTICLE_OPERATOR_UNPACK(C_OP_FadeIn)

class C_OP_FadeOut final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_FadeOut);
    float m_flFadeOutTimeMin,m_flFadeOutTimeMax,m_flFadeOutTimeExp;
    float m_flFadeBias;
    fltx4 m_fl4BiasParam;
    bool m_bProportional,m_bEaseInAndOut,m_bRandomize;
    using OpFunction=void (C_OP_FadeOut::*)(CParticleCollection *,float,void *) const;
    OpFunction m_pOpFunction;
public:
    uint32 GetWrittenAttributes() const override {return 0x80;}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint32 GetReadInitialAttributes() const override {return 0x80;}
    void InitParams(CParticleSystemDefinition *) override
    {
        const float bias=m_flFadeBias==0?.5f:m_flFadeBias;
        m_fl4BiasParam=SubSIMD(ReciprocalSIMD(ReplicateX4(bias)),ReplicateX4(2));
        m_bRandomize=m_flFadeOutTimeMin!=m_flFadeOutTimeMax;
        if(m_bRandomize&&m_flFadeOutTimeMin==0)m_flFadeOutTimeMin=m_flFadeOutTimeMax=FLT_EPSILON;
        static const OpFunction functions[]={
            &C_OP_FadeOut::OperateInternal<false,false,false>,&C_OP_FadeOut::OperateInternal<false,false,true>,
            &C_OP_FadeOut::OperateInternal<false,true,false>,&C_OP_FadeOut::OperateInternal<false,true,true>,
            &C_OP_FadeOut::OperateInternal<true,false,false>,&C_OP_FadeOut::OperateInternal<true,false,true>,
            &C_OP_FadeOut::OperateInternal<true,true,false>,&C_OP_FadeOut::OperateInternal<true,true,true>};
        // Native dispatch tests the stored bias for ordered equality to 0.5.
        m_pOpFunction=functions[int(m_bRandomize)*4+int(m_bProportional)*2+int(m_flFadeBias==.5f)];
    }
    void Operate(CParticleCollection *p,float strength,void *context) const override
    {(this->*m_pOpFunction)(p,strength,context);}
    template<bool Randomize,bool Proportional,bool Bias>
    void OperateInternal(CParticleCollection *p,float,void *) const
    {
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            fltx4 duration=ReplicateX4(m_flFadeOutTimeMin);
            if(Randomize)
            {
                FourInts ids;
                for(int lane=0;lane<4;++lane)ids.m_nValue[lane]=*p->GetIntAttributePtr(PARTICLE_ATTRIBUTE_PARTICLE_ID,first+lane);
                const fltx4 random=Pow_FixedPoint_Exponent_SIMD(p->RandomFloat(ids,p->OperatorRandomSampleOffset()),int(m_flFadeOutTimeExp*4));
                duration=AddSIMD(MulSIMD(random,ReplicateX4(m_flFadeOutTimeMax-m_flFadeOutTimeMin)),duration);
            }
            fltx4 age=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            if(Proportional)age=MulSIMD(age,ReciprocalEstSIMD(life));
            const fltx4 end=Proportional?Four_Ones:life;
            const fltx4 start=SubSIMD(end,duration);
            const fltx4 mask=CmpLtSIMD(start,age);
            if(!IsAnyNegative(mask))continue;
            fltx4 t=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,MulSIMD(SubSIMD(age,start),ReciprocalEstSIMD(SubSIMD(end,start)))));
            const fltx4 initial=LoadAlignedSIMD(p->GetInitialFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,first));
            fltx4 result;
            if(m_bEaseInAndOut)
            {
                const fltx4 curve=SubSIMD(MulSIMD(MulSIMD(t,t),ReplicateX4(3)),MulSIMD(MulSIMD(MulSIMD(t,ReplicateX4(2)),t),t));
                result=MaxSIMD(Four_Zeros,AddSIMD(MulSIMD(curve,SubSIMD(Four_Zeros,initial)),initial));
            }
            else
            {
                if(Bias)
                {
                    const fltx4 denominator=AddSIMD(MulSIMD(SubSIMD(Four_Ones,t),m_fl4BiasParam),Four_Ones);
                    for(int lane=0;lane<4;++lane)SubFloat(t,lane)=SubFloat(t,lane)/SubFloat(denominator,lane);
                }
                result=MulSIMD(SubSIMD(Four_Ones,t),initial);
            }
            float *alpha=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_ALPHA,first);
            StoreAlignedSIMD(alpha,MaskedAssign(mask,result,LoadAlignedSIMD(alpha)));
        }
    }
};
static_assert(sizeof(C_OP_FadeOut)==144,"Native Windows x86 random fade-out layout");
DEFINE_PARTICLE_OPERATOR(C_OP_FadeOut,"Alpha Fade Out Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_FadeOut)
    DMXELEMENT_UNPACK_FIELD("fade out time min",".25",float,m_flFadeOutTimeMin)
    DMXELEMENT_UNPACK_FIELD("fade out time max",".25",float,m_flFadeOutTimeMax)
    DMXELEMENT_UNPACK_FIELD("fade out time exponent","1",float,m_flFadeOutTimeExp)
    DMXELEMENT_UNPACK_FIELD("proportional 0/1","1",bool,m_bProportional)
    DMXELEMENT_UNPACK_FIELD("ease in and out","1",bool,m_bEaseInAndOut)
    DMXELEMENT_UNPACK_FIELD("fade bias","0.5",float,m_flFadeBias)
END_PARTICLE_OPERATOR_UNPACK(C_OP_FadeOut)

class C_OP_FadeInSimple final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_FadeInSimple);
    float m_flFadeInTime;
public:
    uint32 GetWrittenAttributes() const override { return 0x80; }
    uint32 GetReadAttributes() const override { return 0x102; }
    uint32 GetReadInitialAttributes() const override { return 0x80; }
    void Operate(CParticleCollection *particles,float,void *) const override
    { ApplySimpleFade(particles,m_flFadeInTime,false); }
};
DEFINE_PARTICLE_OPERATOR(C_OP_FadeInSimple,"Alpha Fade In Simple",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_FadeInSimple)
    DMXELEMENT_UNPACK_FIELD("proportional fade in time",".25",float,m_flFadeInTime)
END_PARTICLE_OPERATOR_UNPACK(C_OP_FadeInSimple)

class C_OP_FadeOutSimple final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_FadeOutSimple);
    float m_flFadeOutTime;
public:
    uint32 GetWrittenAttributes() const override { return 0x80; }
    uint32 GetReadAttributes() const override { return 0x102; }
    uint32 GetReadInitialAttributes() const override { return 0x80; }
    void Operate(CParticleCollection *particles,float,void *) const override
    { ApplySimpleFade(particles,m_flFadeOutTime,true); }
};
DEFINE_PARTICLE_OPERATOR(C_OP_FadeOutSimple,"Alpha Fade Out Simple",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_FadeOutSimple)
    DMXELEMENT_UNPACK_FIELD("proportional fade out time",".25",float,m_flFadeOutTime)
END_PARTICLE_OPERATOR_UNPACK(C_OP_FadeOutSimple)


class C_OP_ColorInterpolate final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_ColorInterpolate);
    Color m_ColorFade;
    float m_flColorFade[3],m_flFadeStartTime,m_flFadeEndTime;
    int m_nFieldOutput;
    bool m_bEaseInOut;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetReadAttributes() const override {return 0x102;}
    void InitParams(CParticleSystemDefinition *) override
    {for(int a=0;a<3;++a)m_flColorFade[a]=m_ColorFade[a]*(1.0f/255.0f);}
    void Operate(CParticleCollection *p,float,void *) const override
    {
        if(m_flFadeStartTime==m_flFadeEndTime)return;
        const fltx4 scale=ReplicateX4(float(1.0/double(m_flFadeEndTime-m_flFadeStartTime)));
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            const fltx4 mask=CmpLtSIMD(Four_Zeros,life);
            if(!IsAnyNegative(mask))continue;
            const fltx4 elapsed=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
            fltx4 age;
            // Native uses division, not the reciprocal approximation in DivSIMD.
            for(int lane=0;lane<4;++lane)SubFloat(age,lane)=SubFloat(elapsed,lane)/SubFloat(life,lane);
            fltx4 weight=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,MulSIMD(SubSIMD(age,ReplicateX4(m_flFadeStartTime)),scale)));
            if(m_bEaseInOut)
                weight=SubSIMD(MulSIMD(MulSIMD(weight,weight),ReplicateX4(3)),
                    MulSIMD(MulSIMD(MulSIMD(ReplicateX4(2),weight),weight),weight));
            for(int a=0;a<3;++a)
            {
                const fltx4 initial=LoadAlignedSIMD(p->GetInitialFloatAttributePtr(m_nFieldOutput,first)+a*4);
                float *output=p->GetFloatAttributePtrForWrite(m_nFieldOutput,first)+a*4;
                const fltx4 result=AddSIMD(MulSIMD(SubSIMD(ReplicateX4(m_flColorFade[a]),initial),weight),initial);
                StoreAlignedSIMD(output,MaskedAssign(mask,result,LoadAlignedSIMD(output)));
            }
        }
    }
};
static_assert(sizeof(C_OP_ColorInterpolate)==120,"Native Windows x86 color fade layout");
DEFINE_PARTICLE_OPERATOR(C_OP_ColorInterpolate,"Color Fade",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_ColorInterpolate)
    DMXELEMENT_UNPACK_FIELD("color_fade","255 255 255 255",Color,m_ColorFade)
    DMXELEMENT_UNPACK_FIELD("fade_start_time","0",float,m_flFadeStartTime)
    DMXELEMENT_UNPACK_FIELD("fade_end_time","1",float,m_flFadeEndTime)
    DMXELEMENT_UNPACK_FIELD("ease_in_and_out","1",bool,m_bEaseInOut)
    DMXELEMENT_UNPACK_FIELD("output field","6",int,m_nFieldOutput)
END_PARTICLE_OPERATOR_UNPACK(C_OP_ColorInterpolate)


class C_OP_InterpolateRadius final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_InterpolateRadius);
    float m_flStartTime,m_flEndTime,m_flStartScale,m_flEndScale;
    bool m_bEaseInAndOut;
    float m_flBias;
    fltx4 m_fl4BiasParam;
public:
    uint32 GetWrittenAttributes() const override {return 8;}
    uint32 GetReadInitialAttributes() const override {return 8;}
    uint32 GetReadAttributes() const override {return 0x102;}
    void InitParams(CParticleSystemDefinition *) override
    {
        if(m_flBias==0)m_flBias=.5f;
        m_fl4BiasParam=SubSIMD(ReciprocalSIMD(ReplicateX4(m_flBias)),ReplicateX4(2));
    }
    void Operate(CParticleCollection *p,float,void *) const override
    {
        if(!(m_flStartTime<m_flEndTime))return;
        const fltx4 start=ReplicateX4(m_flStartTime),end=ReplicateX4(m_flEndTime);
        const fltx4 inverse=ReciprocalSIMD(SubSIMD(end,start));
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            const fltx4 age=MulSIMD(SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first))),ReciprocalEstSIMD(life));
            const fltx4 mask=AndSIMD(CmpLtSIMD(Four_Zeros,life),AndSIMD(CmpLeSIMD(start,age),CmpLtSIMD(age,end)));
            if(!IsAnyNegative(mask))continue;
            fltx4 weight=MulSIMD(SubSIMD(age,start),inverse);
            if(m_bEaseInAndOut)
                weight=SubSIMD(MulSIMD(MulSIMD(weight,weight),ReplicateX4(3)),
                    MulSIMD(MulSIMD(MulSIMD(weight,ReplicateX4(2)),weight),weight));
            else if(m_flBias!=.5f)
            {
                const fltx4 denominator=AddSIMD(MulSIMD(SubSIMD(Four_Ones,weight),m_fl4BiasParam),Four_Ones);
                for(int lane=0;lane<4;++lane)SubFloat(weight,lane)/=SubFloat(denominator,lane);
            }
            const fltx4 scale=AddSIMD(MulSIMD(weight,ReplicateX4(m_flEndScale-m_flStartScale)),ReplicateX4(m_flStartScale));
            const fltx4 result=MulSIMD(scale,LoadAlignedSIMD(p->GetInitialFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,first)));
            float *output=p->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_RADIUS,first);
            StoreAlignedSIMD(output,MaskedAssign(mask,result,LoadAlignedSIMD(output)));
        }
    }
};
static_assert(sizeof(C_OP_InterpolateRadius)==128,"Native Windows x86 radius scale layout");
DEFINE_PARTICLE_OPERATOR(C_OP_InterpolateRadius,"Radius Scale",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_InterpolateRadius)
    DMXELEMENT_UNPACK_FIELD("start_time","0",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("end_time","1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("radius_start_scale","1",float,m_flStartScale)
    DMXELEMENT_UNPACK_FIELD("radius_end_scale","1",float,m_flEndScale)
    DMXELEMENT_UNPACK_FIELD("ease_in_and_out","0",bool,m_bEaseInAndOut)
    DMXELEMENT_UNPACK_FIELD("scale_bias","0.5",float,m_flBias)
END_PARTICLE_OPERATOR_UNPACK(C_OP_InterpolateRadius)


class C_OP_LerpScalar final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_LerpScalar);
    int m_nFieldOutput;
    float m_flOutput,m_flStartTime,m_flEndTime;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetReadAttributes() const override {return 0x102;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float age=(p->m_flCurTime-*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i))/
                (*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,i)+FLT_EPSILON);
            if(!(m_flStartTime<=age&&age<=m_flEndTime))continue;
            const float initial=*p->GetInitialFloatAttributePtr(m_nFieldOutput,i);
            const float fraction=m_flStartTime==m_flEndTime?1:clamp((age-m_flStartTime)/(m_flEndTime-m_flStartTime),0.f,1.f);
            const float target=m_flStartTime==m_flEndTime?m_flOutput:(m_flOutput-initial)*fraction+initial;
            float *current=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            *current=(target-*current)*strength+*current;
        }
    }
};
static_assert(sizeof(C_OP_LerpScalar)==104,"Native Windows x86 scalar lerp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_LerpScalar,"Lerp Initial Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_LerpScalar)
    DMXELEMENT_UNPACK_FIELD("start time","0",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("end time","1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("value to lerp to","1",float,m_flOutput)
END_PARTICLE_OPERATOR_UNPACK(C_OP_LerpScalar)

class C_OP_LerpVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_LerpVector);
    int m_nFieldOutput;
    Vector m_vecOutput;
    float m_flStartTime,m_flEndTime;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetReadAttributes() const override {return 0x102;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float age=(p->m_flCurTime-*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,i))/
                (*p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,i)+FLT_EPSILON);
            if(!(m_flStartTime<=age&&age<=m_flEndTime))continue;
            const float fraction=(m_flStartTime==m_flEndTime?1:clamp((age-m_flStartTime)/(m_flEndTime-m_flStartTime),0.f,1.f))*strength;
            const float *initial=p->GetInitialFloatAttributePtr(m_nFieldOutput,i);
            float *current=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            for(int a=0;a<3;++a)current[a*4]=(m_vecOutput[a]-initial[a*4])*fraction+initial[a*4];
        }
    }
};
static_assert(sizeof(C_OP_LerpVector)==112,"Native Windows x86 vector lerp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_LerpVector,"Lerp Initial Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_LerpVector)
    DMXELEMENT_UNPACK_FIELD("start time","0",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("end time","1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("value to lerp to","0 0 0",Vector,m_vecOutput)
END_PARTICLE_OPERATOR_UNPACK(C_OP_LerpVector)


class C_OP_LerpEndCapScalar final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_LerpEndCapScalar);
    int m_nFieldOutput;
    float m_flOutput,m_flLerpTime;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    size_t GetRequiredContextBytes() const override {return sizeof(float);}
    void InitializeContextData(CParticleCollection *,void *data) const override {*static_cast<float*>(data)=-FLT_MAX;}
    void Operate(CParticleCollection *p,float strength,void *data) const override
    {
        if(!p->m_bInEndCap)return;
        float &start=*static_cast<float*>(data);
        if(start<0)
        {
            start=p->m_flCurTime;
            // Native snapshots one scalar even for vectors: initial Y/Z remain unchanged.
            for(int i=0;i<p->m_nActiveParticles;++i)
                *p->GetInitialFloatAttributePtrForWrite(m_nFieldOutput,i)=*p->GetFloatAttributePtr(m_nFieldOutput,i);
        }
        const float elapsed=(p->m_flCurTime-start)/(m_flLerpTime+FLT_EPSILON);
        if(!(elapsed<=1))return;
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float fraction=clamp(elapsed,0.f,1.f);
            const float initial=*p->GetInitialFloatAttributePtr(m_nFieldOutput,i);
            float *current=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            *current=(((m_flOutput-initial)*fraction+initial)-*current)*strength+*current;
        }
    }
};
static_assert(sizeof(C_OP_LerpEndCapScalar)==100,"Native Windows x86 end-cap lerp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_LerpEndCapScalar,"Lerp EndCap Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_LerpEndCapScalar)
    DMXELEMENT_UNPACK_FIELD("lerp time","1",float,m_flLerpTime)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("value to lerp to","1",float,m_flOutput)
END_PARTICLE_OPERATOR_UNPACK(C_OP_LerpEndCapScalar)


class C_OP_LerpEndCapVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_LerpEndCapVector);
    int m_nFieldOutput;
    Vector m_vecOutput;
    float m_flLerpTime;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint32 GetReadInitialAttributes() const override {return GetWrittenAttributes();}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    size_t GetRequiredContextBytes() const override {return sizeof(float);}
    void InitializeContextData(CParticleCollection *,void *data) const override {*static_cast<float*>(data)=-FLT_MAX;}
    void Operate(CParticleCollection *p,float strength,void *data) const override
    {
        if(!p->m_bInEndCap)return;
        float &start=*static_cast<float*>(data);
        if(start<0)
        {
            start=p->m_flCurTime;
            // Native snapshots one scalar even for vectors: initial Y/Z remain unchanged.
            for(int i=0;i<p->m_nActiveParticles;++i)
                *p->GetInitialFloatAttributePtrForWrite(m_nFieldOutput,i)=*p->GetFloatAttributePtr(m_nFieldOutput,i);
        }
        const float elapsed=(p->m_flCurTime-start)/(m_flLerpTime+FLT_EPSILON);
        if(!(elapsed<=1))return;
        for(int i=0;i<p->m_nActiveParticles;++i)
        {
            const float fraction=elapsed*strength;
            const float *initial=p->GetInitialFloatAttributePtr(m_nFieldOutput,i);
            float *current=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            for(int a=0;a<3;++a)current[a*4]=(m_vecOutput[a]-initial[a*4])*fraction+initial[a*4];
        }
    }
};
static_assert(sizeof(C_OP_LerpEndCapVector)==108,"Native Windows x86 end-cap lerp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_LerpEndCapVector,"Lerp EndCap Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_LerpEndCapVector)
    DMXELEMENT_UNPACK_FIELD("lerp time","1",float,m_flLerpTime)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
    DMXELEMENT_UNPACK_FIELD("value to lerp to","0 0 0",Vector,m_vecOutput)
END_PARTICLE_OPERATOR_UNPACK(C_OP_LerpEndCapVector)


static void ApplySimpleScalarRamp(CParticleCollection *p,int field,float rate,float start,float end,
    const fltx4 &minimum,const fltx4 &maximum,bool spline,bool easeOut,float strength)
{
    const fltx4 dt=ReplicateX4(p->m_flDt*strength);
    for(int first=0;first<p->m_nActiveParticles;first+=4)
    {
        const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
        const fltx4 age=MulSIMD(SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first))),ReciprocalEstSIMD(life));
        const fltx4 mask=AndSIMD(CmpLtSIMD(Four_Zeros,life),AndSIMD(CmpLeSIMD(ReplicateX4(start),age),CmpLtSIMD(age,ReplicateX4(end))));
        if(!IsAnyNegative(mask))continue;
        float *output=p->GetFloatAttributePtrForWrite(field,first);
        const fltx4 current=LoadAlignedSIMD(output);
        fltx4 delta=MulSIMD(ReplicateX4(rate),dt);
        if(spline)
        {
            fltx4 t=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,MulSIMD(ReplicateX4(1.f/((end-start)+FLT_EPSILON)),SubSIMD(age,ReplicateX4(start)))));
            if(easeOut)t=MulSIMD(MaskedAssign(CmpLtSIMD(ReplicateX4(.5f),t),SubSIMD(Four_Ones,t),t),ReplicateX4(2));
            const fltx4 curve=SubSIMD(MulSIMD(MulSIMD(t,t),ReplicateX4(3)),MulSIMD(MulSIMD(MulSIMD(t,ReplicateX4(2)),t),t));
            delta=MulSIMD(MulSIMD(curve,dt),ReplicateX4(rate));
        }
        const fltx4 result=MaxSIMD(MinSIMD(AddSIMD(delta,current),maximum),minimum);
        StoreAlignedSIMD(output,MaskedAssign(mask,result,current));
    }
}
static void ScalarRampLimits(int field,fltx4 &minimum,fltx4 &maximum)
{
    const uint32 bit=1u<<(unsigned(field)&31u);
    minimum=ReplicateX4((bit&(0x10080u|0x408u))?0.f:-FLT_MAX);
    maximum=ReplicateX4((bit&0x10080u)?1.f:FLT_MAX);
}

class C_OP_RampScalarLinearSimple final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RampScalarLinearSimple);
    float m_Rate,m_flStartTime,m_flEndTime;
    fltx4 m_fl4MinCmp,m_fl4MaxCmp;
    int m_nField;
    
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0x102;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void InitParams(CParticleSystemDefinition *) override {ScalarRampLimits(m_nField,m_fl4MinCmp,m_fl4MaxCmp);}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {ApplySimpleScalarRamp(p,m_nField,m_Rate,m_flStartTime,m_flEndTime,m_fl4MinCmp,m_fl4MaxCmp,false,false,strength);}
};
static_assert(sizeof(C_OP_RampScalarLinearSimple)==160,"Native Windows x86 simple scalar ramp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RampScalarLinearSimple,"Ramp Scalar Linear Simple",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarLinearSimple)
    DMXELEMENT_UNPACK_FIELD("ramp field","3",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("ramp rate","0",float,m_Rate)
    DMXELEMENT_UNPACK_FIELD("start time","0",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("end time","1",float,m_flEndTime)
    
END_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarLinearSimple)

class C_OP_RampScalarSplineSimple final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RampScalarSplineSimple);
    float m_Rate,m_flStartTime,m_flEndTime;
    fltx4 m_fl4MinCmp,m_fl4MaxCmp;
    int m_nField;
    bool m_bEaseOut;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0x102;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void InitParams(CParticleSystemDefinition *) override {ScalarRampLimits(m_nField,m_fl4MinCmp,m_fl4MaxCmp);}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {ApplySimpleScalarRamp(p,m_nField,m_Rate,m_flStartTime,m_flEndTime,m_fl4MinCmp,m_fl4MaxCmp,true,m_bEaseOut,strength);}
};
static_assert(sizeof(C_OP_RampScalarSplineSimple)==160,"Native Windows x86 simple scalar ramp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RampScalarSplineSimple,"Ramp Scalar Spline Simple",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarSplineSimple)
    DMXELEMENT_UNPACK_FIELD("ramp field","3",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("ramp rate","0",float,m_Rate)
    DMXELEMENT_UNPACK_FIELD("start time","0",float,m_flStartTime)
    DMXELEMENT_UNPACK_FIELD("end time","1",float,m_flEndTime)
    DMXELEMENT_UNPACK_FIELD("ease out","0",bool,m_bEaseOut)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarSplineSimple)

class C_OP_RampScalarLinear final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RampScalarLinear);
    float m_RateMin,m_RateMax,m_flStartTime_min,m_flStartTime_max,m_flEndTime_min,m_flEndTime_max;
    fltx4 m_fl4MinCmp,m_fl4MaxCmp;
    int m_nField;
    bool m_bProportionalOp,m_bUsesStartEnd;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void InitParams(CParticleSystemDefinition *) override
    {
        ScalarRampLimits(m_nField,m_fl4MinCmp,m_fl4MaxCmp);
        m_bUsesStartEnd=!(m_flStartTime_min==0&&m_flStartTime_max==0&&m_flEndTime_min==1&&m_flEndTime_max==1&&m_bProportionalOp);
    }
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        const fltx4 dt=ReplicateX4(p->m_flDt*strength);
        const int offset=p->OperatorRandomSampleOffset();
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            FourInts ids;
            for(int lane=0;lane<4;++lane)ids.m_nValue[lane]=*p->GetIntAttributePtr(PARTICLE_ATTRIBUTE_PARTICLE_ID,first+lane);
            const fltx4 rate=AddSIMD(MulSIMD(p->RandomFloat(ids,offset),ReplicateX4(m_RateMax-m_RateMin)),ReplicateX4(m_RateMin));
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            fltx4 mask=CmpLtSIMD(Four_Zeros,life);
            if(m_bUsesStartEnd)
            {
                fltx4 age=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
                if(m_bProportionalOp)age=MulSIMD(age,ReciprocalEstSIMD(life));
                const fltx4 start=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+11),ReplicateX4(m_flStartTime_max-m_flStartTime_min)),ReplicateX4(m_flStartTime_min));
                const fltx4 end=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+12),ReplicateX4(m_flEndTime_max-m_flEndTime_min)),ReplicateX4(m_flEndTime_min));
                mask=AndSIMD(mask,AndSIMD(CmpLeSIMD(start,age),CmpLtSIMD(age,end)));
            }
            float *output=p->GetFloatAttributePtrForWrite(m_nField,first);
            const fltx4 current=LoadAlignedSIMD(output);
            const fltx4 result=MaxSIMD(MinSIMD(AddSIMD(MulSIMD(rate,dt),current),m_fl4MaxCmp),m_fl4MinCmp);
            StoreAlignedSIMD(output,MaskedAssign(mask,result,current));
        }
    }
};
static_assert(sizeof(C_OP_RampScalarLinear)==160,"Native Windows x86 random scalar ramp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RampScalarLinear,"Ramp Scalar Linear Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarLinear)
    DMXELEMENT_UNPACK_FIELD("ramp field","3",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("ramp rate min","0",float,m_RateMin)
    DMXELEMENT_UNPACK_FIELD("ramp rate max","0",float,m_RateMax)
    DMXELEMENT_UNPACK_FIELD("start time min","0",float,m_flStartTime_min)
    DMXELEMENT_UNPACK_FIELD("start time max","0",float,m_flStartTime_max)
    DMXELEMENT_UNPACK_FIELD("end time min","1",float,m_flEndTime_min)
    DMXELEMENT_UNPACK_FIELD("end time max","1",float,m_flEndTime_max)
    DMXELEMENT_UNPACK_FIELD("start/end proportional","1",bool,m_bProportionalOp)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarLinear)

class C_OP_RampScalarSpline final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_RampScalarSpline);
    float m_RateMin,m_RateMax,m_flStartTime_min,m_flStartTime_max,m_flEndTime_min,m_flEndTime_max;
    float m_flBias;
    fltx4 m_fl4MinCmp,m_fl4MaxCmp;
    int m_nField;
    bool m_bProportionalOp,m_bEaseOut;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void InitParams(CParticleSystemDefinition *) override
    {
        ScalarRampLimits(m_nField,m_fl4MinCmp,m_fl4MaxCmp);
    }
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        const fltx4 dt=ReplicateX4(p->m_flDt*strength);
        const int offset=p->OperatorRandomSampleOffset();
        const fltx4 bias=SubSIMD(ReciprocalSIMD(ReplicateX4(m_flBias)),ReplicateX4(2));
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            FourInts ids;
            for(int lane=0;lane<4;++lane)ids.m_nValue[lane]=*p->GetIntAttributePtr(PARTICLE_ATTRIBUTE_PARTICLE_ID,first+lane);
            const fltx4 rate=AddSIMD(MulSIMD(p->RandomFloat(ids,offset),ReplicateX4(m_RateMax-m_RateMin)),ReplicateX4(m_RateMin));
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            fltx4 mask=CmpLtSIMD(Four_Zeros,life);
            fltx4 curve;
            {
                fltx4 age=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
                if(m_bProportionalOp)age=MulSIMD(age,ReciprocalEstSIMD(life));
                const fltx4 start=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+11),ReplicateX4(m_flStartTime_max-m_flStartTime_min)),ReplicateX4(m_flStartTime_min));
                const fltx4 end=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+12),ReplicateX4(m_flEndTime_max-m_flEndTime_min)),ReplicateX4(m_flEndTime_min));
                mask=AndSIMD(mask,AndSIMD(CmpLeSIMD(start,age),CmpLtSIMD(age,end)));
                if(!IsAnyNegative(mask))continue;
                fltx4 inverse;
                for(int lane=0;lane<4;++lane)SubFloat(inverse,lane)=1.f/((SubFloat(end,lane)-SubFloat(start,lane))+FLT_EPSILON);
                fltx4 t=MinSIMD(Four_Ones,MaxSIMD(Four_Zeros,MulSIMD(inverse,SubSIMD(age,start))));
                if(m_bEaseOut)t=MulSIMD(MaskedAssign(CmpLtSIMD(ReplicateX4(.5f),t),SubSIMD(Four_Ones,t),t),ReplicateX4(2));
                const fltx4 denominator=AddSIMD(MulSIMD(SubSIMD(Four_Ones,t),bias),Four_Ones);
                for(int lane=0;lane<4;++lane)SubFloat(curve,lane)=SubFloat(t,lane)/SubFloat(denominator,lane);
            }
            float *output=p->GetFloatAttributePtrForWrite(m_nField,first);
            const fltx4 current=LoadAlignedSIMD(output);
            const fltx4 result=MaxSIMD(MinSIMD(AddSIMD(MulSIMD(MulSIMD(curve,dt),rate),current),m_fl4MaxCmp),m_fl4MinCmp);
            StoreAlignedSIMD(output,MaskedAssign(mask,result,current));
        }
    }
};
static_assert(sizeof(C_OP_RampScalarSpline)==176,"Native Windows x86 random scalar ramp layout");
DEFINE_PARTICLE_OPERATOR(C_OP_RampScalarSpline,"Ramp Scalar Spline Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarSpline)
    DMXELEMENT_UNPACK_FIELD("ramp field","3",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("ramp rate min","0",float,m_RateMin)
    DMXELEMENT_UNPACK_FIELD("ramp rate max","0",float,m_RateMax)
    DMXELEMENT_UNPACK_FIELD("start time min","0",float,m_flStartTime_min)
    DMXELEMENT_UNPACK_FIELD("start time max","0",float,m_flStartTime_max)
    DMXELEMENT_UNPACK_FIELD("end time min","1",float,m_flEndTime_min)
    DMXELEMENT_UNPACK_FIELD("end time max","1",float,m_flEndTime_max)
    DMXELEMENT_UNPACK_FIELD("start/end proportional","1",bool,m_bProportionalOp)
    DMXELEMENT_UNPACK_FIELD("ease out","0",bool,m_bEaseOut)
    DMXELEMENT_UNPACK_FIELD("bias",".5",float,m_flBias)
END_PARTICLE_OPERATOR_UNPACK(C_OP_RampScalarSpline)

class C_OP_OscillateScalarSimple final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_OscillateScalarSimple);
    float m_Rate,m_Frequency;
    int m_nField;
    float m_flOscMult,m_flOscAdd;
    fltx4 m_fl4MinCmp,m_fl4MaxCmp;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 8;}
    void InitParams(CParticleSystemDefinition *) override {ScalarRampLimits(m_nField,m_fl4MinCmp,m_fl4MaxCmp);}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        const fltx4 time=AddSIMD(MulSIMD(ReplicateX4(m_flOscMult),p->m_fl4CurTime),ReplicateX4(m_flOscAdd));
        const fltx4 dt=ReplicateX4(p->m_flDt*strength);
        const fltx4 delta=MulSIMD(MulSIMD(SinEst01SIMD(MulSIMD(time,ReplicateX4(m_Frequency))),ReplicateX4(m_Rate)),dt);
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            float *output=p->GetFloatAttributePtrForWrite(m_nField,first);
            fltx4 value=AddSIMD(LoadAlignedSIMD(output),delta);
            value=MaxSIMD(MinSIMD(value,m_fl4MaxCmp),m_fl4MinCmp);
            StoreAlignedSIMD(output,value);
        }
    }
};
static_assert(sizeof(C_OP_OscillateScalarSimple)==144,"Native Windows x86 simple oscillation layout");
DEFINE_PARTICLE_OPERATOR(C_OP_OscillateScalarSimple,"Oscillate Scalar Simple",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateScalarSimple)
    DMXELEMENT_UNPACK_FIELD("oscillation field","7",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("oscillation rate","0",float,m_Rate)
    DMXELEMENT_UNPACK_FIELD("oscillation frequency","1",float,m_Frequency)
    DMXELEMENT_UNPACK_FIELD("oscillation multiplier","2",float,m_flOscMult)
    DMXELEMENT_UNPACK_FIELD("oscillation start phase",".5",float,m_flOscAdd)
END_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateScalarSimple)

class C_OP_OscillateVectorSimple final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_OscillateVectorSimple);
    Vector m_Rate,m_Frequency;
    int m_nField;
    float m_flOscMult,m_flOscAdd;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetFilter() const override {return 0;}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        const fltx4 time=AddSIMD(MulSIMD(ReplicateX4(m_flOscMult),p->m_fl4CurTime),ReplicateX4(m_flOscAdd));
        const fltx4 dt=ReplicateX4(p->m_flDt*strength);
        const bool clampOutput=(GetWrittenAttributes()&0xc100c0u)!=0;
        for(int axis=0;axis<3;++axis)
        {
        const fltx4 delta=MulSIMD(MulSIMD(SinEst01SIMD(MulSIMD(time,ReplicateX4(m_Frequency[axis]))),ReplicateX4(m_Rate[axis])),dt);
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            float *output=p->GetFloatAttributePtrForWrite(m_nField,first)+axis*4;
            fltx4 value=AddSIMD(LoadAlignedSIMD(output),delta);
            if(clampOutput)value=MaxSIMD(MinSIMD(value,Four_Ones),Four_Zeros);
            StoreAlignedSIMD(output,value);
        }
        }
    }
};
static_assert(sizeof(C_OP_OscillateVectorSimple)==124,"Native Windows x86 simple oscillation layout");
DEFINE_PARTICLE_OPERATOR(C_OP_OscillateVectorSimple,"Oscillate Vector Simple",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateVectorSimple)
    DMXELEMENT_UNPACK_FIELD("oscillation field","0",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("oscillation rate","0 0 0",Vector,m_Rate)
    DMXELEMENT_UNPACK_FIELD("oscillation frequency","1 1 1",Vector,m_Frequency)
    DMXELEMENT_UNPACK_FIELD("oscillation multiplier","2",float,m_flOscMult)
    DMXELEMENT_UNPACK_FIELD("oscillation start phase",".5",float,m_flOscAdd)
END_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateVectorSimple)

class C_OP_OscillateScalar final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_OscillateScalar);
    float m_RateMin,m_RateMax,m_FrequencyMin,m_FrequencyMax;
    int m_nField;
    bool m_bProportional,m_bProportionalOp;
    float m_flStartTime_min,m_flStartTime_max,m_flEndTime_min,m_flEndTime_max,m_flOscMult,m_flOscAdd;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        const fltx4 dt=ReplicateX4(p->m_flDt*strength);
        const int offset=p->OperatorRandomSampleOffset();
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            FourInts ids;
            for(int lane=0;lane<4;++lane)ids.m_nValue[lane]=*p->GetIntAttributePtr(PARTICLE_ATTRIBUTE_PARTICLE_ID,first+lane);
            const fltx4 rate=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+1),ReplicateX4(m_RateMax-m_RateMin)),ReplicateX4(m_RateMin));
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            fltx4 mask=CmpLtSIMD(Four_Zeros,life);
            const fltx4 elapsed=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
            {
                fltx4 age=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
                if(m_bProportionalOp)age=MulSIMD(age,ReciprocalEstSIMD(life));
                const fltx4 start=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+11),ReplicateX4(m_flStartTime_max-m_flStartTime_min)),ReplicateX4(m_flStartTime_min));
                const fltx4 end=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+12),ReplicateX4(m_flEndTime_max-m_flEndTime_min)),ReplicateX4(m_flEndTime_min));
                mask=AndSIMD(mask,AndSIMD(CmpLeSIMD(start,age),CmpLtSIMD(age,end)));
            }
            float *output=p->GetFloatAttributePtrForWrite(m_nField,first);
            const fltx4 current=LoadAlignedSIMD(output);
            const fltx4 frequency=AddSIMD(MulSIMD(p->RandomFloat(ids,offset),ReplicateX4(m_FrequencyMax-m_FrequencyMin)),ReplicateX4(m_FrequencyMin));
            fltx4 phase;
            if(m_bProportional)phase=AddSIMD(MulSIMD(MulSIMD(MulSIMD(ReciprocalEstSIMD(life),elapsed),frequency),ReplicateX4(m_flOscMult)),ReplicateX4(m_flOscAdd));
            else phase=MulSIMD(frequency,AddSIMD(MulSIMD(ReplicateX4(m_flOscMult),p->m_fl4CurTime),ReplicateX4(m_flOscAdd)));
            fltx4 result=AddSIMD(MulSIMD(MulSIMD(SinEst01SIMD(phase),rate),dt),current);
            if(GetWrittenAttributes()&0x10080u)result=MaxSIMD(MinSIMD(result,Four_Ones),Four_Zeros);
            StoreAlignedSIMD(output,MaskedAssign(mask,result,current));
        }
    }
};
static_assert(sizeof(C_OP_OscillateScalar)==136,"Native Windows x86 random scalar oscillation layout");
DEFINE_PARTICLE_OPERATOR(C_OP_OscillateScalar,"Oscillate Scalar",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateScalar)
    DMXELEMENT_UNPACK_FIELD("oscillation field","7",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("oscillation rate min","0",float,m_RateMin)
    DMXELEMENT_UNPACK_FIELD("oscillation rate max","0",float,m_RateMax)
    DMXELEMENT_UNPACK_FIELD("oscillation frequency min","1",float,m_FrequencyMin)
    DMXELEMENT_UNPACK_FIELD("oscillation frequency max","1",float,m_FrequencyMax)
    DMXELEMENT_UNPACK_FIELD("proportional 0/1","1",bool,m_bProportional)
    DMXELEMENT_UNPACK_FIELD("start time min","0",float,m_flStartTime_min)
    DMXELEMENT_UNPACK_FIELD("start time max","0",float,m_flStartTime_max)
    DMXELEMENT_UNPACK_FIELD("end time min","1",float,m_flEndTime_min)
    DMXELEMENT_UNPACK_FIELD("end time max","1",float,m_flEndTime_max)
    DMXELEMENT_UNPACK_FIELD("start/end proportional","1",bool,m_bProportionalOp)
    DMXELEMENT_UNPACK_FIELD("oscillation multiplier","2",float,m_flOscMult)
    DMXELEMENT_UNPACK_FIELD("oscillation start phase",".5",float,m_flOscAdd)
END_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateScalar)

class C_OP_OscillateVector final : public CParticleOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_OP_OscillateVector);
    Vector m_RateMin,m_RateMax,m_FrequencyMin,m_FrequencyMax;
    int m_nField;
    bool m_bProportional,m_bProportionalOp;
    bool m_bAccelerator; // Native layout only: not unpacked or used by this kernel.
    float m_flStartTime_min,m_flStartTime_max,m_flEndTime_min,m_flEndTime_max,m_flOscMult,m_flOscAdd;
public:
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nField)&31u);}
    uint32 GetReadAttributes() const override {return 0x902;}
    uint32 GetFilter() const override {return FILTER_PARAMETER_REMAPPING_MASK;}
    void Operate(CParticleCollection *p,float strength,void *) const override
    {
        const fltx4 dt=ReplicateX4(p->m_flDt*strength);
        const int offset=p->OperatorRandomSampleOffset();
        for(int first=0;first<p->m_nActiveParticles;first+=4)
        {
            FourInts ids;
            for(int lane=0;lane<4;++lane)ids.m_nValue[lane]=*p->GetIntAttributePtr(PARTICLE_ATTRIBUTE_PARTICLE_ID,first+lane);
            const fltx4 life=LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,first));
            fltx4 mask=CmpLtSIMD(Four_Zeros,life);
            const fltx4 elapsed=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
            {
                fltx4 age=SubSIMD(p->m_fl4CurTime,LoadAlignedSIMD(p->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,first)));
                if(m_bProportionalOp)age=MulSIMD(age,ReciprocalEstSIMD(life));
                const fltx4 start=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+11),ReplicateX4(m_flStartTime_max-m_flStartTime_min)),ReplicateX4(m_flStartTime_min));
                const fltx4 end=AddSIMD(MulSIMD(p->RandomFloat(ids,offset+12),ReplicateX4(m_flEndTime_max-m_flEndTime_min)),ReplicateX4(m_flEndTime_min));
                mask=AndSIMD(mask,AndSIMD(CmpLeSIMD(start,age),CmpLtSIMD(age,end)));
            }
            if(!IsAnyNegative(mask))continue;
            const int rateOffsets[]={3,7,9},frequencyOffsets[]={8,12,15};
            for(int axis=0;axis<3;++axis)
            {
            const fltx4 rate=AddSIMD(ReplicateX4(m_RateMin[axis]),MulSIMD(p->RandomFloat(ids,offset+rateOffsets[axis]),ReplicateX4(m_RateMax[axis]-m_RateMin[axis])));
            float *output=p->GetFloatAttributePtrForWrite(m_nField,first)+axis*4;
            const fltx4 current=LoadAlignedSIMD(output);
            const fltx4 frequency=AddSIMD(ReplicateX4(m_FrequencyMin[axis]),MulSIMD(p->RandomFloat(ids,offset+frequencyOffsets[axis]),ReplicateX4(m_FrequencyMax[axis]-m_FrequencyMin[axis])));
            fltx4 phase;
            if(m_bProportional)phase=AddSIMD(MulSIMD(MulSIMD(frequency,MulSIMD(ReciprocalEstSIMD(life),elapsed)),ReplicateX4(m_flOscMult)),ReplicateX4(m_flOscAdd));
            else phase=MulSIMD(frequency,AddSIMD(MulSIMD(ReplicateX4(m_flOscMult),p->m_fl4CurTime),ReplicateX4(m_flOscAdd)));
            fltx4 result=AddSIMD(MulSIMD(MulSIMD(SinEst01SIMD(phase),rate),dt),current);
            if(m_nField==6)result=MaxSIMD(MinSIMD(result,Four_Ones),Four_Zeros);
            StoreAlignedSIMD(output,MaskedAssign(mask,result,current));
            }
        }
    }
};
static_assert(sizeof(C_OP_OscillateVector)==168,"Native Windows x86 random vector oscillation layout");
DEFINE_PARTICLE_OPERATOR(C_OP_OscillateVector,"Oscillate Vector",OPERATOR_GENERIC);
BEGIN_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateVector)
    DMXELEMENT_UNPACK_FIELD("oscillation field","0",int,m_nField)
    DMXELEMENT_UNPACK_FIELD("oscillation rate min","0 0 0",Vector,m_RateMin)
    DMXELEMENT_UNPACK_FIELD("oscillation rate max","0 0 0",Vector,m_RateMax)
    DMXELEMENT_UNPACK_FIELD("oscillation frequency min","1 1 1",Vector,m_FrequencyMin)
    DMXELEMENT_UNPACK_FIELD("oscillation frequency max","1 1 1",Vector,m_FrequencyMax)
    DMXELEMENT_UNPACK_FIELD("proportional 0/1","1",bool,m_bProportional)
    DMXELEMENT_UNPACK_FIELD("start time min","0",float,m_flStartTime_min)
    DMXELEMENT_UNPACK_FIELD("start time max","0",float,m_flStartTime_max)
    DMXELEMENT_UNPACK_FIELD("end time min","1",float,m_flEndTime_min)
    DMXELEMENT_UNPACK_FIELD("end time max","1",float,m_flEndTime_max)
    DMXELEMENT_UNPACK_FIELD("start/end proportional","1",bool,m_bProportionalOp)
    DMXELEMENT_UNPACK_FIELD("oscillation multiplier","2",float,m_flOscMult)
    DMXELEMENT_UNPACK_FIELD("oscillation start phase",".5",float,m_flOscAdd)
END_PARTICLE_OPERATOR_UNPACK(C_OP_OscillateVector)

void RegisterParticleSimpleFadeOperators(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_OscillateScalarFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_OscillateVectorFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_OscillateScalarSimpleFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_OscillateVectorSimpleFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RampScalarLinearFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RampScalarSplineFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RampScalarLinearSimpleFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_RampScalarSplineSimpleFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_LerpEndCapScalarFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_LerpEndCapVectorFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_LerpScalarFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_LerpVectorFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_InterpolateRadiusFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_ColorInterpolateFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_FadeAndKillFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_FadeAndKillForTracersFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_FadeInFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_FadeOutFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_FadeInSimpleFactory);
    manager.AddParticleOperator(FUNCTION_OPERATOR,&s_C_OP_FadeOutSimpleFactory);
}
