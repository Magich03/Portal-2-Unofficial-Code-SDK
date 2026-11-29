#include "particles/particles.h"
#include <cstdio>
#include <cmath>

template<class Tag, typename Tag::Type Member> struct MemberAccess
{
    friend typename Tag::Type Access(Tag) { return Member; }
};
struct UpdatePrevious { using Type=void (CParticleCollection::*)(float); friend Type Access(UpdatePrevious); };
struct Flags { using Type=int CParticleCollection::*; friend Type Access(Flags); };
template struct MemberAccess<UpdatePrevious, &CParticleCollection::UpdatePrevControlPoints>;
template struct MemberAccess<Flags, &CParticleCollection::m_nParticleFlags>;
class Collection : public CParticleCollection
{
public:
    explicit Collection(int count)
    {
        m_nNumControlPointsAllocated=count;
        m_pCPInfo=new CParticleCPInfo[count];
        m_nHighestCP=-1;
        for(int n=0;n<count;++n)
        {
            auto &cp=ControlPoint(n);
            cp.m_Position.Init(0,0,0);
            cp.m_PrevPosition.Init(-999,-999,-999);
        }
    }
};
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"control point line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main()
{
    unsigned interpolations=0;
    for(int count=1;count<=MAX_PARTICLE_CONTROL_POINTS;++count)
    {
        Collection root(count);
        auto *child=new Collection(count);
        auto *grandchild=new Collection(count);
        root.m_Children.AddToHead(child);
        child->m_Children.AddToHead(grandchild);
        const Vector forward(1,0,0),right(0,-1,0),up(0,0,1);
        // Setters are supplied native inline code and propagate to descendants.
        for(int n=0;n<count;++n)
        {
            root.SetControlPoint(n,Vector(n,2*n,-n));
            root.SetControlPointOrientation(n,forward,right,up);
        }
        CHECK(root.GetHighestControlPoint()==count-1);
        CHECK(child->GetHighestControlPoint()==count-1);
        CHECK(grandchild->GetHighestControlPoint()==count-1);
        (root.*Access(UpdatePrevious{}))(0.125f);
        CHECK(root.m_flPreviousDt==0.125f);
        CHECK((root.*Access(Flags{}))==(PCFLAGS_FIRST_FRAME|PCFLAGS_PREV_CONTROL_POINTS_INITIALIZED));
        CHECK((child->*Access(Flags{}))==PCFLAGS_FIRST_FRAME);
        for(int n=0;n<count;++n)
        {
            Vector before;
            root.GetControlPointAtPrevTime(n,&before);
            CHECK(before==Vector(n,2*n,-n));
            child->GetControlPointAtPrevTime(n,&before);
            CHECK(before==Vector(-999,-999,-999));
            root.SetControlPoint(n,Vector(n+8,2*n-4,-n+16));
        }
        root.m_flCurTime=10.0f;
        root.m_flDt=0.5f; // Deliberately different from previousDt.
        for(int n=0;n<count;++n)
        for(int step=-2;step<=6;++step)
        {
            const float time=9.5f+step*0.125f;
            const float fraction=step<0?0.0f:step*0.25f;
            Vector position,f,r,u;
            root.GetControlPointAtTime(n,time,&position);
            CHECK(position==Vector(n+8*fraction,2*n-4*fraction,-n+16*fraction));
            root.GetControlPointOrientationAtTime(n,time,&f,&r,&u);
            CHECK(f==forward && r==right && u==up);
            ++interpolations;
        }
        root.m_flDt=0;
        Vector position;
        root.GetControlPointAtTime(0,-100,&position);
        CHECK(position==Vector(8,-4,16));
    }
    // A collection without an initialized control point still updates time/flags.
    Collection empty(0);
    (empty.*Access(UpdatePrevious{}))(0.25f);
    CHECK(empty.GetHighestControlPoint()==-1 && empty.m_flPreviousDt==0.25f);
    CHECK((empty.*Access(Flags{}))==3);
    printf("%u control point interpolation/orientation cases and 64 hierarchy/history fixtures passed\n",interpolations);
    return 0;
}
