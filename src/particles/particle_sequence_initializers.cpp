#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <utility>
#include <cmath>
#include "bitmap/psheet.h"

namespace
{
struct SequenceContext
{
    int next;
    int sequence[64];
};
static_assert(sizeof(SequenceContext) == 260, "Native sequence context layout");
}

class C_INIT_RandomSequence final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomSequence);
    int m_nSequenceMin;
    int m_nSequenceMax;
    bool m_bShuffle;
    bool m_bLinear;
    void Shuffle(CParticleCollection *particles, SequenceContext &context) const
    {
        for (int i = m_nSequenceMax; i > m_nSequenceMin; --i)
            std::swap(context.sequence[i], context.sequence[particles->RandomInt(m_nSequenceMin, i)]);
    }
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER_MASK; }
    size_t GetRequiredContextBytes() const override { return sizeof(SequenceContext); }
    void InitializeContextData(CParticleCollection *particles, void *data) const override
    {
        if (!m_bShuffle && !m_bLinear) return;
        // Native sequence sheets have at most 64 entries; ordered modes index
        // this context by the sequence number, not by a zero-based range offset.
        Assert(m_nSequenceMin >= 0 && m_nSequenceMin <= m_nSequenceMax && m_nSequenceMax < 64);
        auto &context = *static_cast<SequenceContext *>(data);
        context.next = m_nSequenceMin;
        for (int i = m_nSequenceMin; i <= m_nSequenceMax; ++i) context.sequence[i] = i;
        if (m_bShuffle) Shuffle(particles, context);
    }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *data) const override
    {
        for (int i = first; i < first + count; ++i)
        {
            int sequence;
            if (!m_bShuffle && !m_bLinear) sequence = particles->RandomInt(m_nSequenceMin, m_nSequenceMax);
            else
            {
                auto &context = *static_cast<SequenceContext *>(data);
                if (context.next > m_nSequenceMax)
                {
                    if (m_bShuffle) Shuffle(particles, context);
                    context.next = m_nSequenceMin;
                }
                sequence = context.sequence[context.next++];
            }
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER, i) = static_cast<float>(sequence);
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomSequence, "Sequence Random", OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomSequence)
    DMXELEMENT_UNPACK_FIELD("sequence_min", "0", int, m_nSequenceMin)
    DMXELEMENT_UNPACK_FIELD("sequence_max", "0", int, m_nSequenceMax)
    DMXELEMENT_UNPACK_FIELD("shuffle", "0", bool, m_bShuffle)
    DMXELEMENT_UNPACK_FIELD("linear", "0", bool, m_bLinear)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomSequence)

class C_INIT_RandomSecondSequence final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomSecondSequence);
    int m_nSequenceMin;
    int m_nSequenceMax;
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER1_MASK; }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        for (int i = first; i < first + count; ++i)
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER1, i) =
                static_cast<float>(particles->RandomInt(m_nSequenceMin, m_nSequenceMax));
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomSecondSequence, "Sequence Two Random", OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomSecondSequence)
    DMXELEMENT_UNPACK_FIELD("sequence_min", "0", int, m_nSequenceMin)
    DMXELEMENT_UNPACK_FIELD("sequence_max", "0", int, m_nSequenceMax)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomSecondSequence)

class C_INIT_SequenceFromCP final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_SequenceFromCP);
    // Native leaves this unexposed flag uninitialized despite always expiring
    // exhausted particles. Initialize it so lifetime storage is writable.
    bool m_bKillUnused=true,m_bRadiusScale;
    int m_nCP;
    Vector m_vecOffset;
    bool HasOffset() const {return m_vecOffset.x!=0||m_vecOffset.y!=0||m_vecOffset.z!=0;}
public:
    uint32 GetWrittenAttributes() const override {return (HasOffset()?0x205u:0x200u)|(m_bKillUnused?2u:0u);}
    uint32 GetReadAttributes() const override {return HasOffset()?0xcu:0u;}
    uint64 GetReadControlPointMask() const override
    {const unsigned shift=unsigned(m_nCP)&255u;return shift<64?uint64(1)<<shift:0;}
    bool InitMultipleOverride() override {return true;}
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        if(count<=0)return;
        Vector digits=particles->GetControlPointAtCurrentTime(MAX(0,m_nCP));
        int total=0;
        for(int axis=0;axis<3;++axis)
        {
            const float length=std::log10(digits[axis]*10.0f);
            if(std::isfinite(length)&&length>0&&double(length)<2147483648.0)total+=int(length);
        }
        Vector offset=m_vecOffset*float(MIN(total,count)-1)*.5f;
        int axis=2;
        for(int i=first;i<first+count;++i)
        {
            // Check the index before reading; native scans one element before
            // its local array once the last component is exhausted.
            while(axis>=0&&(!std::isfinite(digits[axis])||digits[axis]<1.0f))--axis;
            if(axis<0)
            {*particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_LIFE_DURATION,i)=-1;continue;}
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER,i)=
                float(std::fmod(double(digits[axis]),10.0)+double(axis*10));
            digits[axis]=std::floor(digits[axis]*.1f);
            if(HasOffset())
            {
                const float scale=m_bRadiusScale?*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,i):1.0f;
                float *position=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_XYZ,i);
                float *previous=particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_PREV_XYZ,i);
                for(int a=0;a<3;++a){const float delta=offset[a]*scale;position[a*4]+=delta;previous[a*4]+=delta;}
                offset-=m_vecOffset;
            }
        }
    }
};
static_assert(sizeof(C_INIT_SequenceFromCP)==112,"Native Windows x86 sequence-from-CP layout");
DEFINE_PARTICLE_OPERATOR(C_INIT_SequenceFromCP,"Sequence From Control Point",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_SequenceFromCP)
    DMXELEMENT_UNPACK_FIELD("control point","1",int,m_nCP)
    DMXELEMENT_UNPACK_FIELD("per particle spatial offset","0 0 0",Vector,m_vecOffset)
    DMXELEMENT_UNPACK_FIELD("offset propotional to radius","0",bool,m_bRadiusScale)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_SequenceFromCP)


class C_INIT_SequenceLifeTime final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_SequenceLifeTime);
    float m_flFramerate;
public:
    uint32 GetWrittenAttributes() const override {return 2;}
    uint32 GetReadAttributes() const override {return 0x200;}
    bool InitMultipleOverride() override {return true;}
    void InitNewParticlesScalar(CParticleCollection *particles,int first,int count,int,void *) const override
    {
        if(m_flFramerate==0||!particles->m_Sheet)return;
        for(int i=first;i<first+count;++i)
        {
            const int sequence=int(*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER,i));
            const float span=particles->m_Sheet->m_SheetInfo[sequence].m_flFrameSpan;
            *particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_LIFE_DURATION,i)=span==0?1.0f:span/m_flFramerate;
        }
    }
};
static_assert(sizeof(C_INIT_SequenceLifeTime)==96,"Native Windows x86 sequence lifetime layout");
DEFINE_PARTICLE_OPERATOR(C_INIT_SequenceLifeTime,"Lifetime From Sequence",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_SequenceLifeTime)
    DMXELEMENT_UNPACK_FIELD("Frames Per Second","30",float,m_flFramerate)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_SequenceLifeTime)

void RegisterParticleSequenceInitializers(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomSequenceFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomSecondSequenceFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_SequenceFromCPFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_SequenceLifeTimeFactory);
}
