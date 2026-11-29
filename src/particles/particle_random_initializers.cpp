#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "particle_builtin_operators.h"
#include <cmath>

void CParticleOperatorInstance::InitScalarAttributeRandomRangeExpScalar(
    int attribute, float minimum, float maximum, float exponent,
    CParticleCollection *particles, int first, int count) const
{
    if (!m_bStrengthFastPath)
    {
        float strength;
        particles->CheckIfOperatorShouldRun(this, &strength, false);
        minimum *= strength;
        maximum *= strength;
    }
    for (int i = first; i < first + count; ++i)
        *particles->GetFloatAttributePtrForWrite(attribute, i) = exponent == 1.0f ?
            particles->RandomFloat(minimum, maximum) : particles->RandomFloatExp(minimum, maximum, exponent);
}

void CParticleOperatorInstance::InitScalarAttributeRandomRangeExpBlock(
    int attribute, float minimum, float maximum, float exponent,
    CParticleCollection *particles, int firstBlock, int blockCount, bool invert) const
{
    if (!m_bStrengthFastPath)
    {
        float strength;
        particles->CheckIfOperatorShouldRun(this, &strength, false);
        minimum *= strength;
        maximum *= strength;
    }
    const fltx4 low = ReplicateX4(minimum), range = ReplicateX4(maximum - minimum);
    const int randomContext = GetSIMDRandContext();
    for (int block = firstBlock; block < firstBlock + blockCount; ++block)
    {
        fltx4 sample = RandSIMD(randomContext);
        // Native passes the truncated exponent directly to the fixed-point
        // helper (whose unit is one quarter), except for the linear fast path.
        if (exponent != 1.0f) sample = Pow_FixedPoint_Exponent_SIMD(sample, static_cast<int>(exponent));
        fltx4 result = AddSIMD(MulSIMD(sample, range), low);
        if (invert)
        {
            const fltx4 positive = CmpLeSIMD(ReplicateX4(0.5f), RandSIMD(randomContext));
            const fltx4 sign = OrSIMD(AndSIMD(positive, Four_Ones), AndNotSIMD(positive, ReplicateX4(-1.0f)));
            result = MulSIMD(result, sign);
        }
        StoreAlignedSIMD(particles->GetFloatAttributePtrForWrite(attribute, block * 4), result);
    }
    ReleaseSIMDRandContext(randomContext);
}

class C_INIT_RandomLifeTime final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomLifeTime);
    float m_fLifetimeMin;
    float m_fLifetimeMax;
    float m_fLifetimeRandExponent;
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_LIFE_DURATION_MASK; }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        InitScalarAttributeRandomRangeExpScalar(PARTICLE_ATTRIBUTE_LIFE_DURATION, m_fLifetimeMin, m_fLifetimeMax, m_fLifetimeRandExponent, particles, first, count);
    }
    void InitNewParticlesBlock(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        InitScalarAttributeRandomRangeExpBlock(PARTICLE_ATTRIBUTE_LIFE_DURATION, m_fLifetimeMin, m_fLifetimeMax, m_fLifetimeRandExponent, particles, first, count);
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomLifeTime, "Lifetime Random", OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomLifeTime)
    DMXELEMENT_UNPACK_FIELD("lifetime_min", "0", float, m_fLifetimeMin)
    DMXELEMENT_UNPACK_FIELD("lifetime_max", "0", float, m_fLifetimeMax)
    DMXELEMENT_UNPACK_FIELD("lifetime_random_exponent", "1", float, m_fLifetimeRandExponent)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomLifeTime)

class C_INIT_RandomRadius final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomRadius);
    float m_flRadiusMin;
    float m_flRadiusMax;
    float m_flRadiusRandExponent;
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_RADIUS_MASK; }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        InitScalarAttributeRandomRangeExpScalar(PARTICLE_ATTRIBUTE_RADIUS, m_flRadiusMin, m_flRadiusMax, m_flRadiusRandExponent, particles, first, count);
    }
    void InitNewParticlesBlock(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        InitScalarAttributeRandomRangeExpBlock(PARTICLE_ATTRIBUTE_RADIUS, m_flRadiusMin, m_flRadiusMax, m_flRadiusRandExponent, particles, first, count);
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomRadius, "Radius Random", OPERATOR_PI_RADIUS);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomRadius)
    DMXELEMENT_UNPACK_FIELD("radius_min", "1", float, m_flRadiusMin)
    DMXELEMENT_UNPACK_FIELD("radius_max", "1", float, m_flRadiusMax)
    DMXELEMENT_UNPACK_FIELD("radius_random_exponent", "1", float, m_flRadiusRandExponent)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomRadius)

class C_INIT_RandomAlpha final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomAlpha);
    int m_nAlphaMin;
    int m_nAlphaMax;
    float m_flAlphaMin;
    float m_flAlphaMax;
    float m_flAlphaRandExponent;
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_ALPHA_MASK; }
    void InitParams(CParticleSystemDefinition *) override
    {
        m_flAlphaMin = static_cast<float>(m_nAlphaMin) * (1.0f / 255.0f);
        m_flAlphaMax = static_cast<float>(m_nAlphaMax) * (1.0f / 255.0f);
    }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        InitScalarAttributeRandomRangeExpScalar(PARTICLE_ATTRIBUTE_ALPHA, m_flAlphaMin, m_flAlphaMax, m_flAlphaRandExponent, particles, first, count);
    }
    void InitNewParticlesBlock(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        InitScalarAttributeRandomRangeExpBlock(PARTICLE_ATTRIBUTE_ALPHA, m_flAlphaMin, m_flAlphaMax, m_flAlphaRandExponent, particles, first, count);
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomAlpha, "Alpha Random", OPERATOR_PI_ALPHA);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomAlpha)
    DMXELEMENT_UNPACK_FIELD("alpha_min", "255", int, m_nAlphaMin)
    DMXELEMENT_UNPACK_FIELD("alpha_max", "255", int, m_nAlphaMax)
    DMXELEMENT_UNPACK_FIELD("alpha_random_exponent", "1", float, m_flAlphaRandExponent)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomAlpha)

class C_INIT_RandomTrailLength final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomTrailLength);
    float m_flMinLength;
    float m_flMaxLength;
    float m_flLengthRandExponent;
public:
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_TRAIL_LENGTH_MASK; }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *) const override
    { InitScalarAttributeRandomRangeExpScalar(PARTICLE_ATTRIBUTE_TRAIL_LENGTH, m_flMinLength, m_flMaxLength, m_flLengthRandExponent, particles, first, count); }
    void InitNewParticlesBlock(CParticleCollection *particles, int first, int count, int, void *) const override
    { InitScalarAttributeRandomRangeExpBlock(PARTICLE_ATTRIBUTE_TRAIL_LENGTH, m_flMinLength, m_flMaxLength, m_flLengthRandExponent, particles, first, count); }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomTrailLength, "Trail Length Random", OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomTrailLength)
    DMXELEMENT_UNPACK_FIELD("length_min", "0.1", float, m_flMinLength)
    DMXELEMENT_UNPACK_FIELD("length_max", "0.1", float, m_flMaxLength)
    DMXELEMENT_UNPACK_FIELD("length_random_exponent", "1", float, m_flLengthRandExponent)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomTrailLength)

class CGeneralRandomRotation : public CParticleInitializerOperatorInstance
{
protected:
    float m_flDegreesMin;
    float m_flDegreesMax;
    float m_flDegrees;
    float m_flRadiansMin;
    float m_flRadiansMax;
    float m_flRadians;
    float m_flRotationRandExponent;
    bool m_bRandomlyFlipDirection;
public:
    virtual int GetAttributeToInit() const = 0;
    uint32 GetReadAttributes() const override { return 0; }
    uint32 GetWrittenAttributes() const override { return 1u << GetAttributeToInit(); }
    void InitParams(CParticleSystemDefinition *) override
    {
        constexpr double radiansPerDegree = 0.017453292519943295;
        m_flRadians = static_cast<float>(double(m_flDegrees) * radiansPerDegree);
        m_flRadiansMin = static_cast<float>(double(m_flDegreesMin) * radiansPerDegree);
        m_flRadiansMax = static_cast<float>(double(m_flDegreesMax) * radiansPerDegree);
    }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        for (int i = first; i < first + count; ++i)
        {
            float value = particles->RandomFloatExp(m_flRadiansMin, m_flRadiansMax, m_flRotationRandExponent) + m_flRadians;
            if (m_bRandomlyFlipDirection && particles->RandomFloat(-1.0f, 1.0f) < 0.0f) value = -value;
            *particles->GetFloatAttributePtrForWrite(GetAttributeToInit(), i) = value;
        }
    }
    void InitNewParticlesBlock(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        // The native block path omits the constant angle and uses the shared
        // strength-scaled helper; the scalar path above adds it without scaling.
        InitScalarAttributeRandomRangeExpBlock(GetAttributeToInit(), m_flRadiansMin, m_flRadiansMax,
            m_flRotationRandExponent, particles, first, count, m_bRandomlyFlipDirection);
    }
};

class C_INIT_RandomRotation final : public CGeneralRandomRotation
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomRotation);
public:
    int GetAttributeToInit() const override { return PARTICLE_ATTRIBUTE_ROTATION; }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomRotation, "Rotation Random", OPERATOR_PI_ROTATION);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomRotation)
    DMXELEMENT_UNPACK_FIELD("rotation_initial", "0", float, m_flDegrees)
    DMXELEMENT_UNPACK_FIELD("rotation_offset_min", "0", float, m_flDegreesMin)
    DMXELEMENT_UNPACK_FIELD("rotation_offset_max", "360", float, m_flDegreesMax)
    DMXELEMENT_UNPACK_FIELD("rotation_random_exponent", "1", float, m_flRotationRandExponent)
    DMXELEMENT_UNPACK_FIELD("randomly_flip_direction", "1", bool, m_bRandomlyFlipDirection)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomRotation)

class C_INIT_RandomRotationSpeed final : public CGeneralRandomRotation
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomRotationSpeed);
public:
    int GetAttributeToInit() const override { return PARTICLE_ATTRIBUTE_ROTATION_SPEED; }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomRotationSpeed, "Rotation Speed Random", OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomRotationSpeed)
    DMXELEMENT_UNPACK_FIELD("rotation_speed_constant", "0", float, m_flDegrees)
    DMXELEMENT_UNPACK_FIELD("rotation_speed_random_min", "0", float, m_flDegreesMin)
    DMXELEMENT_UNPACK_FIELD("rotation_speed_random_max", "360", float, m_flDegreesMax)
    DMXELEMENT_UNPACK_FIELD("rotation_speed_random_exponent", "1", float, m_flRotationRandExponent)
    DMXELEMENT_UNPACK_FIELD("randomly_flip_direction", "1", bool, m_bRandomlyFlipDirection)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomRotationSpeed)

class C_INIT_RandomYaw final : public CGeneralRandomRotation
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomYaw);
public:
    // Yaw's native schema has no direction-flip setting. Define the inherited
    // flag rather than depending on the native factory's uninitialized byte.
    C_INIT_RandomYaw() { m_bRandomlyFlipDirection=false; }
    int GetAttributeToInit() const override { return PARTICLE_ATTRIBUTE_YAW; }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomYaw, "Rotation Yaw Random", OPERATOR_PI_YAW);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomYaw)
    DMXELEMENT_UNPACK_FIELD("yaw_initial", "0", float, m_flDegrees)
    DMXELEMENT_UNPACK_FIELD("yaw_offset_min", "0", float, m_flDegreesMin)
    DMXELEMENT_UNPACK_FIELD("yaw_offset_max", "360", float, m_flDegreesMax)
    DMXELEMENT_UNPACK_FIELD("yaw_random_exponent", "1", float, m_flRotationRandExponent)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomYaw)

class C_INIT_RandomYawFlip final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomYawFlip);
    float m_flPercent;
public:
    uint32 GetReadAttributes() const override { return PARTICLE_ATTRIBUTE_YAW_MASK; }
    uint32 GetWrittenAttributes() const override { return PARTICLE_ATTRIBUTE_YAW_MASK; }
    bool InitMultipleOverride() override { return true; }
    void InitNewParticlesScalar(CParticleCollection *particles, int first, int count, int, void *) const override
    {
        for (int i = first; i < first + count; ++i)
        {
            if (m_flPercent > particles->RandomFloat(0.0f, 1.0f))
            {
                float *yaw = particles->GetFloatAttributePtrForWrite(PARTICLE_ATTRIBUTE_YAW, i);
                // The native divisor is float pi promoted to double; the added
                // angle is double pi. Keep both constants at their native precision.
                *yaw = static_cast<float>(std::fmod(double(*yaw), 3.1415927410125732) + 3.141592653589793);
            }
        }
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomYawFlip, "Rotation Yaw Flip Random", OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomYawFlip)
    DMXELEMENT_UNPACK_FIELD("Flip Percentage", ".5", float, m_flPercent)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomYawFlip)

class C_INIT_RandomScalar final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomScalar);
    float m_flMin,m_flMax,m_flExponent;int m_nFieldOutput;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 1u<<(m_nFieldOutput&31);}
    void InitNewParticlesScalar(CParticleCollection *p,int first,int count,int,void *) const override
    {InitScalarAttributeRandomRangeExpScalar(m_nFieldOutput,m_flMin,m_flMax,m_flExponent,p,first,count);}
    void InitNewParticlesBlock(CParticleCollection *p,int first,int count,int,void *) const override
    {InitScalarAttributeRandomRangeExpBlock(m_nFieldOutput,m_flMin,m_flMax,m_flExponent,p,first,count,false);}
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomScalar,"Scalar Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomScalar)
    DMXELEMENT_UNPACK_FIELD("min","0",float,m_flMin)
    DMXELEMENT_UNPACK_FIELD("max","0",float,m_flMax)
    DMXELEMENT_UNPACK_FIELD("exponent","1",float,m_flExponent)
    DMXELEMENT_UNPACK_FIELD("output field","3",int,m_nFieldOutput)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomScalar)

class C_INIT_RandomVector final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomVector);
    Vector m_vecMin,m_vecMax;int m_nFieldOutput;
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 1u<<(m_nFieldOutput&31);}
    void InitNewParticlesScalar(CParticleCollection *p,int first,int count,int,void *) const override
    {
        for(int i=first;i<first+count;++i)
        {Vector value;p->RandomVector(m_vecMin,m_vecMax,&value);float *out=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);out[0]=value.x;out[4]=value.y;out[8]=value.z;}
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomVector,"Vector Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomVector)
    DMXELEMENT_UNPACK_FIELD("min","0 0 0",Vector,m_vecMin)
    DMXELEMENT_UNPACK_FIELD("max","0 0 0",Vector,m_vecMax)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomVector)

class C_INIT_RandomVectorComponent final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomVectorComponent);
    float m_flMin,m_flMax;int m_nFieldOutput,m_nComponent;
public:
    uint32 GetReadAttributes() const override {return GetWrittenAttributes();}
    uint32 GetWrittenAttributes() const override {return 1u<<(m_nFieldOutput&31);}
    bool InitMultipleOverride() override {return true;}
    void InitParams(CParticleSystemDefinition *) override {m_nComponent=MAX(0,MIN(2,m_nComponent));}
    void InitNewParticlesScalar(CParticleCollection *p,int first,int count,int,void *) const override
    {
        for(int i=first;i<first+count;++i)
            p->GetFloatAttributePtrForWrite(m_nFieldOutput,i)[4*m_nComponent]=p->RandomFloat(m_flMin,m_flMax);
    }
};
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomVectorComponent,"Vector Component Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomVectorComponent)
    DMXELEMENT_UNPACK_FIELD("min","0",float,m_flMin)
    DMXELEMENT_UNPACK_FIELD("max","0",float,m_flMax)
    DMXELEMENT_UNPACK_FIELD("component 0/1/2 X/Y/Z","0",int,m_nComponent)
    DMXELEMENT_UNPACK_FIELD("output field","0",int,m_nFieldOutput)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomVectorComponent)
static_assert(sizeof(C_INIT_RandomScalar)==108&&sizeof(C_INIT_RandomVector)==120&&sizeof(C_INIT_RandomVectorComponent)==108,"Native random-field layouts");


class C_INIT_RandomColor final : public CParticleInitializerOperatorInstance
{
    DECLARE_PARTICLE_OPERATOR(C_INIT_RandomColor);
    float m_flNormColorMin[3],m_flNormColorMax[3];
    Color m_ColorMin,m_ColorMax,m_TintMin,m_TintMax;
    float m_flTintPerc,m_flUpdateThreshold;
    int m_nTintCP,m_nFieldOutput,m_nTintBlendMode;
    float m_flLightAmplification;
    Vector Lighting(CParticleCollection *p,void *data) const
    {
        Color light(255,255,255,255);
        if(p->m_pParent&&p->m_pParent->m_LocalLightingCP==m_nTintCP)
            light=p->m_pParent->m_LocalLighting;
        else
        {
            Vector position;p->GetControlPointAtTime(m_nTintCP,p->m_flCurTime,&position);
            Vector &previous=*static_cast<Vector*>(data);
            if((previous-position).Length()>=m_flUpdateThreshold||p->m_LocalLightingCP==-1)
            {
                g_pParticleSystemMgr->Query()->GetLightingAtPoint(position,light);
                p->m_LocalLighting=light;p->m_LocalLightingCP=m_nTintCP;previous=position;
            }
            else light=p->m_LocalLighting;
        }
        Vector tint;const float factor=m_flLightAmplification*(1.0f/255.0f);
        for(int a=0;a<3;++a)tint[a]=MAX(int(m_TintMin[a]),MIN(int(m_TintMax[a]),int(light[a])))*factor;
        return tint;
    }
    float Blend(float base,float tint,bool simd) const
    {
        float target=tint;
        switch(m_nTintBlendMode)
        {
        case 1:target=tint<.5f?base*2*tint:1-(1-base)*2*(1-tint);break;
        case 2:target=MIN(base,tint);break;
        case 3:target=MAX(base,tint);break;
        case 4:target=base*tint;break;
        }
        const float value=(target-base)*m_flTintPerc+base;
        // SSE min returns the second operand for NaN, unlike scalar comparisons.
        return simd?((value<1)?value:1):((1<=value)?1:value);
    }
public:
    uint32 GetReadAttributes() const override {return 0;}
    uint32 GetWrittenAttributes() const override {return 1u<<(unsigned(m_nFieldOutput)&31u);}
    uint64 GetReadControlPointMask() const override
    {const unsigned shift=unsigned(m_nTintCP)&255u;return shift<64?uint64(1)<<shift:0;}
    size_t GetRequiredContextBytes() const override {return sizeof(Vector);}
    void InitializeContextData(CParticleCollection *,void *data) const override
    {*static_cast<Vector*>(data)=vec3_origin;}
    void InitParams(CParticleSystemDefinition *) override
    {for(int a=0;a<3;++a){m_flNormColorMin[a]=m_ColorMin[a]*(1.0f/255.0f);m_flNormColorMax[a]=m_ColorMax[a]*(1.0f/255.0f);}}
    void InitNewParticlesScalar(CParticleCollection *p,int first,int count,int,void *data) const override
    {
        const bool tinted=m_flTintPerc!=0;const Vector tint=tinted?Lighting(p,data):Vector(0,0,0);
        for(int i=first;i<first+count;++i)
        {
            const float sample=p->RandomFloat(0,1);float *color=p->GetFloatAttributePtrForWrite(m_nFieldOutput,i);
            for(int a=0;a<3;++a)
            {
                const float base=(m_flNormColorMax[a]-m_flNormColorMin[a])*sample+m_flNormColorMin[a];
                color[a*4]=tinted?Blend(base,tint[a],false):base;
            }
        }
    }
    void InitNewParticlesBlock(CParticleCollection *p,int first,int count,int,void *data) const override
    {
        const int context=GetSIMDRandContext();
        const bool tinted=m_flTintPerc!=0;const Vector tint=tinted?Lighting(p,data):Vector(0,0,0);
        if(!tinted||(m_nTintBlendMode>=0&&m_nTintBlendMode<=4))
        for(int block=first;block<first+count;++block)
        {
            const fltx4 samples=RandSIMD(context);
            for(int a=0;a<3;++a)
            {
                const fltx4 base=AddSIMD(MulSIMD(ReplicateX4(m_flNormColorMax[a]-m_flNormColorMin[a]),samples),ReplicateX4(m_flNormColorMin[a]));
                float *color=p->GetFloatAttributePtrForWrite(m_nFieldOutput,block*4)+a*4;
                for(int lane=0;lane<4;++lane)color[lane]=tinted?Blend(SubFloat(base,lane),tint[a],true):SubFloat(base,lane);
            }
        }
        ReleaseSIMDRandContext(context);
    }
};
static_assert(sizeof(C_INIT_RandomColor)==156,"Native Windows x86 random color layout");
DEFINE_PARTICLE_OPERATOR(C_INIT_RandomColor,"Color Random",OPERATOR_GENERIC);
BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK(C_INIT_RandomColor)
    DMXELEMENT_UNPACK_FIELD("color1","255 255 255 255",Color,m_ColorMin)
    DMXELEMENT_UNPACK_FIELD("color2","255 255 255 255",Color,m_ColorMax)
    DMXELEMENT_UNPACK_FIELD("tint_perc","0.0",float,m_flTintPerc)
    DMXELEMENT_UNPACK_FIELD("tint control point","0",int,m_nTintCP)
    DMXELEMENT_UNPACK_FIELD("tint clamp min","0 0 0 0",Color,m_TintMin)
    DMXELEMENT_UNPACK_FIELD("tint clamp max","255 255 255 255",Color,m_TintMax)
    DMXELEMENT_UNPACK_FIELD("tint update movement threshold","32",float,m_flUpdateThreshold)
    DMXELEMENT_UNPACK_FIELD("tint blend mode","0",int,m_nTintBlendMode)
    DMXELEMENT_UNPACK_FIELD("light amplification amount","1",float,m_flLightAmplification)
    DMXELEMENT_UNPACK_FIELD("output field","6",int,m_nFieldOutput)
END_PARTICLE_OPERATOR_UNPACK(C_INIT_RandomColor)

void RegisterParticleRandomInitializers(CParticleSystemMgr &manager)
{
    manager.AddParticleOperator(FUNCTION_INITIALIZER,&s_C_INIT_RandomColorFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomLifeTimeFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomRadiusFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomAlphaFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomTrailLengthFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomRotationFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomRotationSpeedFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomYawFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomYawFlipFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomScalarFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomVectorFactory);
    manager.AddParticleOperator(FUNCTION_INITIALIZER, &s_C_INIT_RandomVectorComponentFactory);
}
