#include "particles/particles.h"
#include <cstdarg>

namespace
{
// The attribute schema belongs to the library, not a live manager instance.
const EAttributeDataType kAttributeTypes[MAX_PARTICLE_ATTRIBUTES] = {
    PARTICLE_ATTRIBUTE_XYZ_DATATYPE, PARTICLE_ATTRIBUTE_LIFE_DURATION_DATATYPE,
    PARTICLE_ATTRIBUTE_PREV_XYZ_DATATYPE, PARTICLE_ATTRIBUTE_RADIUS_DATATYPE,
    PARTICLE_ATTRIBUTE_ROTATION_DATATYPE, PARTICLE_ATTRIBUTE_ROTATION_SPEED_DATATYPE,
    PARTICLE_ATTRIBUTE_TINT_RGB_DATATYPE, PARTICLE_ATTRIBUTE_ALPHA_DATATYPE,
    PARTICLE_ATTRIBUTE_CREATION_TIME_DATATYPE, PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER_DATATYPE,
    PARTICLE_ATTRIBUTE_TRAIL_LENGTH_DATATYPE, PARTICLE_ATTRIBUTE_PARTICLE_ID_DATATYPE,
    PARTICLE_ATTRIBUTE_YAW_DATATYPE, PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER1_DATATYPE,
    PARTICLE_ATTRIBUTE_HITBOX_INDEX_DATATYPE, PARTICLE_ATTRIBUTE_HITBOX_RELATIVE_XYZ_DATATYPE,
    PARTICLE_ATTRIBUTE_ALPHA2_DATATYPE, PARTICLE_ATTRIBUTE_SCRATCH_VEC_DATATYPE,
    PARTICLE_ATTRIBUTE_SCRATCH_FLOAT_DATATYPE, PARTICLE_ATTRIBUTE_UNUSED_DATATYPE,
    PARTICLE_ATTRIBUTE_PITCH_DATATYPE, PARTICLE_ATTRIBUTE_NORMAL_DATATYPE,
    PARTICLE_ATTRIBUTE_GLOW_RGB_DATATYPE, PARTICLE_ATTRIBUTE_GLOW_ALPHA_DATATYPE
};
}

void CParticleSnapshot::Purge()
{
    m_Container.Purge();
    m_pContainer = nullptr;
    for (int &index : m_ParticleAttributeToContainerAttribute) index = -1;
    for (int &index : m_ContainerAttributeToParticleAttribute) index = -1;
}

bool CParticleSnapshot::AddAttributeMapping(int field, int attribute, const char *function)
{
    if (field < 0 || field >= MAX_SOA_FIELDS || attribute < 0 || attribute >= MAX_PARTICLE_ATTRIBUTES ||
        (m_ParticleAttributeToContainerAttribute[attribute] != -1 && m_ParticleAttributeToContainerAttribute[attribute] != field) ||
        (m_ContainerAttributeToParticleAttribute[field] != -1 && m_ContainerAttributeToParticleAttribute[field] != attribute))
    {
        Warning("CParticleSnapshot::%s: invalid attribute mapping\n", function);
        Purge();
        return false;
    }
    m_ParticleAttributeToContainerAttribute[attribute] = field;
    m_ContainerAttributeToParticleAttribute[field] = attribute;
    return true;
}

bool CParticleSnapshot::ValidateAttributeMapping(int field, int attribute, const char *function)
{
    if (!m_pContainer || m_pContainer->GetAttributeType(field) != kAttributeTypes[attribute] ||
        !m_pContainer->HasAllocatedMemory(field))
    {
        Warning("CParticleSnapshot::%s: mapped field has wrong type or no allocated storage\n", function);
        Purge();
        return false;
    }
    return true;
}

bool CParticleSnapshot::Init(int x, int y, int z, const AttributeMapVector &maps)
{
    if (x < 1 || y < 1 || z < 1 || maps.Count() == 0) return false;
    Purge();
    m_pContainer = &m_Container;
    for (int i = 0; i < maps.Count(); ++i)
    {
        const AttributeMap &map = maps[i];
        if (!AddAttributeMapping(map.m_nContainerAttribute, map.m_nParticleAttribute, "Init")) return false;
        m_Container.SetAttributeType(map.m_nContainerAttribute, kAttributeTypes[map.m_nParticleAttribute], true);
    }
    m_Container.AllocateData(x, y, z);
    return true;
}

bool CParticleSnapshot::InitExternal(CSOAContainer *container, const AttributeMapVector &maps)
{
    if (!container || container == &m_Container || maps.Count() == 0) return false;
    Purge();
    m_pContainer = container;
    for (int i = 0; i < maps.Count(); ++i)
    {
        const AttributeMap &map = maps[i];
        if (!AddAttributeMapping(map.m_nContainerAttribute, map.m_nParticleAttribute, "InitExternal") ||
            !ValidateAttributeMapping(map.m_nContainerAttribute, map.m_nParticleAttribute, "InitExternal")) return false;
    }
    return true;
}

bool CParticleSnapshot::Init(int x, int y, int z, ...)
{
    AttributeMapVector maps;
    va_list args;
    va_start(args, z);
    for (int field = va_arg(args, int); field != -1; field = va_arg(args, int))
        maps.AddToTail(AttributeMap(field, va_arg(args, int)));
    va_end(args);
    return Init(x, y, z, maps);
}

bool CParticleSnapshot::InitExternal(CSOAContainer *container, ...)
{
    AttributeMapVector maps;
    va_list args;
    va_start(args, container);
    for (int field = va_arg(args, int); field != -1; field = va_arg(args, int))
        maps.AddToTail(AttributeMap(field, va_arg(args, int)));
    va_end(args);
    return InitExternal(container, maps);
}
