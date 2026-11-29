#pragma once
#include "tier1/utlvector.h"
#include "tier1/utlstringmap.h"

class CParticleSystemDefinition;
class CDmxElement;
struct DmxElementUnpackStructure_t;
const DmxElementUnpackStructure_t *GetParticleChildUnpackStructure();

// Internal dictionary layout used by the native Portal 2 manager.
// Named and ID-only definitions occupy separate lookup paths.
// Native destruction purges ID entries; named replacement deletes its old definition.
class CParticleSystemDictionary
{
public:
    CParticleSystemDictionary() : m_ParticleNameMap(true, 32) {}
    ~CParticleSystemDictionary();
    void DestroyExistingElement(CDmxElement *element);
    CParticleSystemDefinition *AddParticleSystem(CDmxElement *element);
    CUtlStringMap<CParticleSystemDefinition *> m_ParticleNameMap;
    CUtlVector<CParticleSystemDefinition *> m_ParticleIdMap;
};
