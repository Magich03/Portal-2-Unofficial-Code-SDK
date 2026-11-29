#include "particles/particles.h"
#include "tier0/memalloc.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include "interfaces/interfaces.h"
#include "particle_material_system_test_interface.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"collection line %d: %s\n",__LINE__,#x); return 1; } } while(0)
CParticleSystemMgr *g_pParticleSystemMgr=nullptr;
class Collection : public CParticleCollection { public: Collection() = default; };
class CachedMesh : public ICachedPerFrameMeshData
{
public:
    explicit CachedMesh(int &count) : freed(count) {}
    void Free() override { ++freed; }
private:
    int &freed;
};
class FrameMaterialSystem final : public TestMaterialSystem
{
public:
    uint32 frame=0;int queries=0;
    unsigned int GetCurrentFrameCount() override {++queries;return frame;}
};
int TestFrameCacheReset()
{
    auto *saved=g_pMaterialSystem;FrameMaterialSystem system;g_pMaterialSystem=&system;
    int cases=0;
    for(unsigned mask:{0u,1u,0x55u,0xffu})for(uint32 oldFrame:{0u,1u,0xffffffffu})
    for(uint32 newFrame:{0u,1u,2u,0xffffffffu})
    {
        int freed=0;
        CachedMesh meshes[]={CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),CachedMesh(freed)};
        int occupied=0;
        {
            Collection c;const int before=system.queries;c.ResetParticleCache();CHECK(system.queries==before);
            auto *cache=c.GetCachedParticleBatches();cache->m_nLastValidParticleCacheFrame=oldFrame;cache->m_nCachedRenderListCount=37;
            for(int slot=0;slot<8;++slot)if(mask&(1u<<slot)){cache->SetCachedBatch(slot,&meshes[slot]);++occupied;}
            system.frame=newFrame;c.ResetParticleCache();CHECK(system.queries==before+1);
            CHECK(cache->m_nLastValidParticleCacheFrame==newFrame);
            CHECK(cache->m_nCachedRenderListCount==(oldFrame==newFrame?37:0));
            CHECK(freed==(oldFrame==newFrame?0:occupied));
            for(int slot=0;slot<8;++slot)CHECK(cache->GetCachedBatch(slot)==((oldFrame==newFrame&&(mask&(1u<<slot)))?&meshes[slot]:nullptr));
            c.ResetParticleCache();CHECK(system.queries==before+2 && freed==(oldFrame==newFrame?0:occupied));
        }
        CHECK(freed==occupied);++cases;
    }
    g_pMaterialSystem=saved;CHECK(cases==48);return 0;
}

int main()
{
    CHECK(TestFrameCacheReset()==0);
    static_assert(sizeof(Collection) == 912, "native x86 collection layout");
    // Named native PDB field spans only: padding bytes have no defined C++ value.
    const unsigned ranges[][2] = {
        {0, 12}, // m_Sheet
        {12, 1}, // m_bTriedLoadingSheet
        {16, 16}, // m_fl4CurTime
        {32, 4}, // m_nPaddedActiveParticles
        {36, 4}, // m_flCurTime
        {40, 4}, // m_flPrevSimTime
        {44, 4}, // m_flTargetDrawTime
        {48, 4}, // m_nActiveParticles
        {52, 4}, // m_flDt
        {56, 4}, // m_flPreviousDt
        {60, 4}, // m_flNextSleepTime
        {64, 12}, // m_pDef
        {76, 4}, // m_nAllocatedParticles
        {80, 4}, // m_nMaxAllowedParticles
        {84, 1}, // m_bDormant
        {85, 1}, // m_bEmissionStopped
        {86, 1}, // m_bPendingRestart
        {87, 1}, // m_bQueuedStartEmission
        {88, 1}, // m_bFrozen
        {89, 1}, // m_bInEndCap
        {92, 4}, // m_LocalLightingCP
        {96, 4}, // m_LocalLighting
        {100, 4}, // m_nNumControlPointsAllocated
        {104, 4}, // m_pCPInfo
        {108, 4}, // m_pOperatorContextData
        {112, 4}, // m_pNext
        {116, 4}, // m_pPrev
        {120, 16}, // m_pCollisionCacheData
        {136, 4}, // m_pParent
        {140, 4}, // m_Children
        {144, 12}, // m_Center
        {156, 4}, // m_pRenderable
        {160, 1}, // m_bBoundsValid
        {164, 12}, // m_MinBounds
        {176, 12}, // m_MaxBounds
        {188, 4}, // m_nHighestCP
        {192, 4}, // m_nAttributeMemorySize
        {196, 4}, // m_pParticleMemory
        {200, 4}, // m_pParticleInitialMemory
        {204, 4}, // m_pConstantMemory
        {208, 4}, // m_pPreviousAttributeMemory
        {212, 4}, // m_nPerParticleInitializedAttributeMask
        {216, 4}, // m_nPerParticleUpdatedAttributeMask
        {220, 4}, // m_nPerParticleReadInitialAttributeMask
        {224, 192}, // m_ParticleAttributes
        {416, 192}, // m_ParticleInitialAttributes
        {608, 192}, // m_PreviousFrameAttributes
        {800, 4}, // m_pConstantAttributes
        {808, 8}, // m_nControlPointReadMask
        {816, 8}, // m_nControlPointNonPositionalMask
        {824, 4}, // m_nParticleFlags
        {828, 1}, // m_bIsScrubbable
        {828, 1}, // m_bIsRunningInitializers
        {828, 1}, // m_bIsRunningOperators
        {828, 1}, // m_bIsTranslucent
        {828, 1}, // m_bIsTwoPass
        {828, 1}, // m_bAnyUsesPowerOfTwoFrameBufferTexture
        {828, 1}, // m_bAnyUsesFullFrameBufferTexture
        {828, 1}, // m_bIsBatchable
        {829, 1}, // m_bIsOrderImportant
        {829, 1}, // m_bRunForParentApplyKillList
        {830, 1}, // m_bUsesPowerOfTwoFrameBufferTexture
        {831, 1}, // m_bUsesFullFrameBufferTexture
        {832, 4}, // m_nDrawnFrames
        {836, 4}, // m_nUniqueParticleId
        {840, 4}, // m_nRandomQueryCount
        {844, 4}, // m_nRandomSeed
        {848, 4}, // m_nOperatorRandomSampleOffset
        {852, 4}, // m_flMinDistSqr
        {856, 4}, // m_flMaxDistSqr
        {860, 4}, // m_flOOMaxDistSqr
        {864, 12}, // m_vecLastCameraPos
        {876, 4}, // m_flLastMinDistSqr
        {880, 4}, // m_flLastMaxDistSqr
        {884, 4}, // m_nNumParticlesToKill
        {888, 4}, // m_pParticleKillList
        {892, 4}, // m_pNextDef
        {896, 4}, // m_pPrevDef
        {900, 4}, // m_pCachedParticleBatches
        {904, 4}, // m_pRenderOp
    };
    unsigned char expected[912]{};
    const float previousDt=0.05f, inverseDistance=1.0f;
    const int flags=1, minusOne=-1;
    memcpy(expected+0x38,&previousDt,4);
    memcpy(expected+0x35c,&inverseDistance,4);
    memcpy(expected+0x338,&flags,4);
    memcpy(expected+0x5c,&minusOne,4);
    memset(expected+0x60,255,4);
    int freed=0;
    CachedMesh meshes[]={CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),
        CachedMesh(freed),CachedMesh(freed),CachedMesh(freed),CachedMesh(freed)};
    for(int iteration=0;iteration<256;++iteration)
    {
        auto *root=new Collection;
        CHECK((reinterpret_cast<uintptr_t>(root)&15)==0);
        for(auto &range:ranges)
        {
            const auto *bytes=reinterpret_cast<unsigned char*>(root);
            if(range[0]==0x33d) CHECK((bytes[range[0]] & 3)==0);
            else CHECK(memcmp(bytes+range[0],expected+range[0],range[1])==0);
        }
        auto *batches=root->GetCachedParticleBatches();
        CHECK(batches && batches==root->GetCachedParticleBatches());
        CHECK(batches->m_nLastValidParticleCacheFrame==static_cast<uint32>(-1));
        CHECK(batches->m_nCachedRenderListCount==0);
        for(int n=0;n<MAX_CACHED_PARTICLE_BATCHES;++n)
        {
            CHECK(batches->m_pCachedBatches[n]==nullptr);
            batches->SetCachedBatch(n,&meshes[n]);
        }
        batches->m_nLastValidParticleCacheFrame=123;
        CHECK(root->GetCachedParticleBatches()->m_nLastValidParticleCacheFrame==123);
        // Exercise recursive ownership and independently allocated control-point caches.
        for(int child=0;child<4;++child)
        {
            auto *p=new Collection;
            p->m_pParent=root;
            p->m_pCPInfo=new CParticleCPInfo[3];
            p->m_nNumControlPointsAllocated=3;
            for(int cp=0;cp<3;++cp)
            {
                p->m_pCPInfo[cp].m_CPHitBox.m_pHitBoxes=new ModelHitBoxInfo_t[2];
                p->m_pCPInfo[cp].m_CPHitBox.m_pPrevBoxes=new ModelHitBoxInfo_t[2];
            }
            p->m_pOperatorContextData=static_cast<uint8*>(MemAlloc_AllocAligned(128,16));
            for(auto &cache:p->m_pCollisionCacheData)
                cache=static_cast<CWorldCollideContextData*>(MemAlloc_AllocAligned(64,16));
            // Every other child owns one cached batch; others never allocate a cache.
            if(child&1) p->GetCachedParticleBatches()->SetCachedBatch(child,&meshes[child]);
            p->m_Children.AddToHead(new Collection);
            root->m_Children.AddToHead(p);
        }
        delete root;
        CHECK(freed==(iteration+1)*(MAX_CACHED_PARTICLE_BATCHES+2));
    }
    puts("256 native-default checks and 2304 recursive collection lifecycles and 2560 cached mesh releases passed");
    return 0;
}
