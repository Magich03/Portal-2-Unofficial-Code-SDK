#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "tier1/strtools.h"

namespace
{
const char *const operatorAliases[][2] = {
    {"alpha_fade", "Alpha Fade and Decay"},
    {"alpha_fade_in_random", "Alpha Fade In Random"},
    {"alpha_fade_out_random", "Alpha Fade Out Random"},
    {"basic_movement", "Movement Basic"},
    {"color_fade", "Color Fade"},
    {"controlpoint_light", "Color Light From Control Point"},
    {"Dampen Movement Relative to Control Point", "Movement Dampen Relative to Control Point"},
    {"Distance Between Control Points Scale", "Remap Distance Between Two Control Points to Scalar"},
    {"Distance to Control Points Scale", "Remap Distance to Control Point to Scalar"},
    {"lifespan_decay", "Lifespan Decay"},
    {"lock to bone", "Movement Lock to Bone"},
    {"postion_lock_to_controlpoint", "Movement Lock to Control Point"},
    {"maintain position along path", "Movement Maintain Position Along Path"},
    {"Match Particle Velocities", "Movement Match Particle Velocities"},
    {"Max Velocity", "Movement Max Velocity"},
    {"noise", "Noise Scalar"},
    {"vector noise", "Noise Vector"},
    {"oscillate_scalar", "Oscillate Scalar"},
    {"oscillate_vector", "Oscillate Vector"},
    {"Orient Rotation to 2D Direction", "Rotation Orient to 2D Direction"},
    {"radius_scale", "Radius Scale"},
    {"Random Cull", "Cull Random"},
    {"remap_scalar", "Remap Scalar"},
    {"rotation_movement", "Rotation Basic"},
    {"rotation_spin", "Rotation Spin Roll"},
    {"rotation_spin yaw", "Rotation Spin Yaw"},
    {"alpha_random", "Alpha Random"},
    {"color_random", "Color Random"},
    {"create from parent particles", "Position From Parent Particles"},
    {"Create In Hierarchy", "Position In CP Hierarchy"},
    {"random position along path", "Position Along Path Random"},
    {"random position on model", "Position on Model Random"},
    {"sequential position along path", "Position Along Path Sequential"},
    {"position_offset_random", "Position Modify Offset Random"},
    {"position_warp_random", "Position Modify Warp Random"},
    {"position_within_box", "Position Within Box Random"},
    {"position_within_sphere", "Position Within Sphere Random"},
    {"Inherit Velocity", "Velocity Inherit from Control Point"},
    {"Initial Repulsion Velocity", "Velocity Repulse from World"},
    {"Initial Velocity Noise", "Velocity Noise"},
    {"Initial Scalar Noise", "Remap Noise to Scalar"},
    {"Lifespan from distance to world", "Lifetime from Time to Impact"},
    {"Pre-Age Noise", "Lifetime Pre-Age Noise"},
    {"lifetime_random", "Lifetime Random"},
    {"radius_random", "Radius Random"},
    {"random yaw", "Rotation Yaw Random"},
    {"Randomly Flip Yaw", "Rotation Yaw Flip Random"},
    {"rotation_random", "Rotation Random"},
    {"rotation_speed_random", "Rotation Speed Random"},
    {"sequence_random", "Sequence Random"},
    {"second_sequence_random", "Sequence Two Random"},
    {"trail_length_random", "Trail Length Random"},
    {"velocity_random", "Velocity Random"},
};
}

void CParticleSystemDefinition::ParseOperators(const char *key, ParticleFunctionType_t type,
    CDmxElement *element, CUtlVector<CParticleOperatorInstance *> &output)
{
    if (!element || type<0 || type>=PARTICLE_FUNCTION_COUNT) return;
    const auto *attribute=element->GetAttribute(key);
    if (!attribute || attribute->GetType()!=AT_ELEMENT_ARRAY) return;
    auto &factories=g_pParticleSystemMgr->m_ParticleOperators[type];
    const auto &elements=attribute->GetArray<CDmxElement *>();
    for (int i=0; i<elements.Count(); ++i)
    {
        CDmxElement *entry=elements[i];
        if (!entry) continue;
        const char *name=entry->GetValueString("functionName");
        for (const auto &alias:operatorAliases)
        {
            if (!Q_stricmp(name,alias[0]))
            {
                name=alias[1];
                // Native parsing writes the migrated name on the containing element.
                element->LockForChanges(true);
                element->SetValue("functionName",name);
                element->LockForChanges(false);
                break;
            }
        }
        IParticleOperatorDefinition *factory=nullptr;
        for (int j=0; j<factories.Count(); ++j)
        {
            auto *candidate=factories[j];
            if (candidate && candidate->GetName() && !Q_stricmp(name,candidate->GetName()))
            { factory=candidate; break; }
        }
        if (!factory)
        {
            if (factories.Count()) Warning("Didn't find particle function %s\n",name);
            continue;
        }
        CParticleOperatorInstance *instance=factory->CreateInstance(entry->GetId());
        if (!instance) continue;
        if (const auto *unpack=factory->GetUnpackStructure()) entry->UnpackIntoStructure(instance,unpack);
        instance->InitParams(this);
        instance->CheckForFastPath();
        m_nAttributeReadMask|=instance->GetReadAttributes();
        m_nControlPointReadMask|=instance->GetReadControlPointMask();
        m_nControlPointNonPositionalMask|=instance->GetNonPositionalControlPointMask();
        switch(type)
        {
        case FUNCTION_INITIALIZER:
        case FUNCTION_EMITTER:
            m_nPerParticleInitializedAttributeMask|=instance->GetWrittenAttributes();
            break;
        case FUNCTION_RENDERER:
        case FUNCTION_OPERATOR:
        case FUNCTION_FORCEGENERATOR:
        case FUNCTION_CONSTRAINT:
            m_nPerParticleUpdatedAttributeMask|=instance->GetWrittenAttributes();
            m_nInitialAttributeReadMask|=instance->GetReadInitialAttributes();
            break;
        default: break;
        }
        if ((instance->GetReadInitialAttributes()|instance->GetReadAttributes())&PARTICLE_ATTRIBUTE_PARTICLE_ID_MASK)
        {
            m_nInitialAttributeReadMask|=PARTICLE_ATTRIBUTE_PARTICLE_ID_MASK;
            m_nPerParticleInitializedAttributeMask|=PARTICLE_ATTRIBUTE_PARTICLE_ID_MASK;
        }
        output.AddToTail(instance);
    }
}
