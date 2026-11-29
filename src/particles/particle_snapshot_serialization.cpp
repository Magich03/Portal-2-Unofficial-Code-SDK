#include "particles/particles.h"
#include "dmxloader/dmxloader.h"
#include "dmxloader/utlsoacontainer_serialization.h"
#include "tier1/strtools.h"

BEGIN_DMXELEMENT_UNPACK(CParticleSnapshot)
    DMXELEMENT_UNPACK_FIELD_ARRAY("particle_attribute_to_container_attribute", "-1", int, m_ParticleAttributeToContainerAttribute)
    DMXELEMENT_UNPACK_FIELD_ARRAY("container_attribute_to_particle_attribute", "-1", int, m_ContainerAttributeToParticleAttribute)
END_DMXELEMENT_UNPACK(CParticleSnapshot, s_pParticleSnapshotUnpack)

namespace
{
struct SnapshotDmxScope
{
    CDmxElement *root = nullptr;
    SnapshotDmxScope() { BeginDMXContext(); }
    ~SnapshotDmxScope() { if (root) CleanupDMX(root); EndDMXContext(true); }
};

bool ReadMapping(const CDmxElement *element, const char *name, int *indices, int count)
{
    for (int i = 0; i < count; ++i) indices[i] = -1;
    const CDmxAttribute *attribute = element->GetAttribute(name);
    if (!attribute) return true;
    if (attribute->GetType() != AT_INT_ARRAY) return false;
    const CUtlVector<int> &values = attribute->GetArray<int>();
    for (int i = 0; i < count && i < values.Count(); ++i) indices[i] = values[i];
    return true;
}
}

bool CParticleSnapshot::Serialize(const char *path, bool textMode)
{
    if (!path || !IsValid()) return false;
    const char *extension = V_GetFileExtension(path);
    if (!extension || V_stricmp(extension, "psf")) return false;
    SnapshotDmxScope context;
    context.root = CreateDmxElement("CDmeElement");
    CDmxElement *snapshot = CreateDmxElement("CDmeParticleSnapshot");
    context.root->SetValue("particle_snapshot", snapshot);
    snapshot->SetValue("version", int(PARTICLE_SNAPSHOT_DMX_VERSION));
    snapshot->AddAttributesFromStructure(this, s_pParticleSnapshotUnpack);
    CDmxElement *container = CreateDmxElement("CDmeSOAContainer");
    snapshot->SetValue("container", container);
    if (!SerializeCSOAContainer(m_pContainer, container)) return false;
    return SerializeDMX(path, "GAME", textMode, context.root);
}

bool CParticleSnapshot::EmbeddedContainerIsValid()
{
    m_pContainer = &m_Container;
    int forwardCount = 0, reverseCount = 0;
    for (int attribute = 0; attribute < MAX_PARTICLE_ATTRIBUTES; ++attribute)
    {
        const int field = m_ParticleAttributeToContainerAttribute[attribute];
        if (field == -1) continue;
        if (!AddAttributeMapping(field, attribute, "Unserialize") ||
            !ValidateAttributeMapping(field, attribute, "Unserialize")) return false;
        ++forwardCount;
    }
    for (int field = 0; field < MAX_SOA_FIELDS; ++field)
    {
        const int attribute = m_ContainerAttributeToParticleAttribute[field];
        if (attribute == -1) continue;
        if (!AddAttributeMapping(field, attribute, "Unserialize") ||
            !ValidateAttributeMapping(field, attribute, "Unserialize")) return false;
        ++reverseCount;
    }
    if (!forwardCount || !reverseCount) { Purge(); return false; }
    return true;
}

bool CParticleSnapshot::Unserialize(const char *path)
{
    if (!path) return false;
    SnapshotDmxScope context;
    if (!UnserializeDMX(path, "GAME", true, &context.root) &&
        !UnserializeDMX(path, "GAME", false, &context.root)) return false;
    const CDmxElement *snapshot = context.root ? context.root->GetValue<CDmxElement *>("particle_snapshot") : nullptr;
    Purge();
    if (!snapshot || snapshot->GetValue<int>("version", -1) != PARTICLE_SNAPSHOT_DMX_VERSION) return false;
    const CDmxElement *container = snapshot->GetValue<CDmxElement *>("container");
    if (!ReadMapping(snapshot, "particle_attribute_to_container_attribute", m_ParticleAttributeToContainerAttribute, MAX_PARTICLE_ATTRIBUTES) ||
        !ReadMapping(snapshot, "container_attribute_to_particle_attribute", m_ContainerAttributeToParticleAttribute, MAX_SOA_FIELDS) ||
        !UnserializeCSOAContainer(&m_Container, container))
    {
        Purge();
        return false;
    }
    return EmbeddedContainerIsValid();
}

void CParticleSnapshot::CheckParticleAttributesForChanges()
{
    static_assert(MAX_PARTICLE_ATTRIBUTES == 24 && MAX_SOA_FIELDS == 32,
                  "Update the versioned particle snapshot mapping schema");
}
