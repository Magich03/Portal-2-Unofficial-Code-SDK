#ifdef PARTICLE_NATIVE_DECLARATIONS
#include "../../src/third_party/portal2-reference/public/materialsystem/imesh.h"
#include "../../src/third_party/portal2-reference/public/particles/particles.h"
#else
#include "particles/particles.h"
#endif

static_assert(sizeof(void *) == 4, "This probe validates Windows x86 only");

int ParticleLayoutProbe(IParticleSystemQuery *query, CParticleCollection *collection,
                       CParticleSnapshot *snapshot, CParticleSystemMgr *manager)
{
    return sizeof(*query) + sizeof(*collection) + sizeof(*snapshot) + sizeof(*manager);
}

#ifdef PARTICLE_NATIVE_DECLARATIONS
bool ParticleSolidProbe(IParticleSystemQuery *query, const Vector &point, int mask)
{
    return query->IsPointInSolid(point, mask);
}
#endif
