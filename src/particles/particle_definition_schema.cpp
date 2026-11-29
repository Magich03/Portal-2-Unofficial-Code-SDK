#include "particles/particles.h"
#include "dmxloader/dmxelement.h"

BEGIN_DMXELEMENT_UNPACK(CParticleSystemDefinition)
    DMXELEMENT_UNPACK_FIELD("max_particles", "1000", int, m_nMaxParticles)
    DMXELEMENT_UNPACK_FIELD("initial_particles", "0", int, m_nInitialParticles)
    DMXELEMENT_UNPACK_FIELD_UTLSTRING_USERDATA("material", "vgui/white", m_MaterialName, "vmtPicker")
    DMXELEMENT_UNPACK_FIELD("bounding_box_min", "-10 -10 -10", Vector, m_BoundingBoxMin)
    DMXELEMENT_UNPACK_FIELD("bounding_box_max", "10 10 10", Vector, m_BoundingBoxMax)
    DMXELEMENT_UNPACK_FIELD("cull_radius", "0", float, m_flCullRadius)
    DMXELEMENT_UNPACK_FIELD("cull_cost", "1", float, m_flCullFillCost)
    DMXELEMENT_UNPACK_FIELD("cull_control_point", "0", int, m_nCullControlPoint)
    DMXELEMENT_UNPACK_FIELD_UTLSTRING("cull_replacement_definition", "", m_CullReplacementName)
    DMXELEMENT_UNPACK_FIELD_UTLSTRING("fallback replacement definition", "", m_FallbackReplacementName)
    DMXELEMENT_UNPACK_FIELD("fallback max count", "-1", int, m_nFallbackMaxCount)
    DMXELEMENT_UNPACK_FIELD("radius", "5", float, m_flConstantRadius)
    DMXELEMENT_UNPACK_FIELD("color", "255 255 255 255", Color, m_ConstantColor)
    DMXELEMENT_UNPACK_FIELD("rotation", "0", float, m_flConstantRotation)
    DMXELEMENT_UNPACK_FIELD("rotation_speed", "0", float, m_flConstantRotationSpeed)
    DMXELEMENT_UNPACK_FIELD("normal", "0 0 1", Vector, m_ConstantNormal)
    DMXELEMENT_UNPACK_FIELD_USERDATA("sequence_number", "0", int, m_nConstantSequenceNumber, "sheetsequencepicker")
    DMXELEMENT_UNPACK_FIELD_USERDATA("sequence_number 1", "0", int, m_nConstantSequenceNumber1, "sheetsequencepicker_second")
    DMXELEMENT_UNPACK_FIELD("group id", "0", int, m_nGroupID)
    DMXELEMENT_UNPACK_FIELD("maximum time step", "0.1", float, m_flMaximumTimeStep)
    DMXELEMENT_UNPACK_FIELD("maximum sim tick rate", "0.0", float, m_flMaximumSimTime)
    DMXELEMENT_UNPACK_FIELD("minimum sim tick rate", "0.0", float, m_flMinimumSimTime)
    DMXELEMENT_UNPACK_FIELD("minimum rendered frames", "0", int, m_nMinimumFrames)
    DMXELEMENT_UNPACK_FIELD("control point to disable rendering if it is the camera", "-1", int, m_nSkipRenderControlPoint)
    DMXELEMENT_UNPACK_FIELD("control point to only enable rendering if it is the camera", "-1", int, m_nAllowRenderControlPoint)
    DMXELEMENT_UNPACK_FIELD("maximum draw distance", "100000.0", float, m_flMaxDrawDistance)
    DMXELEMENT_UNPACK_FIELD("time to sleep when not drawn", "8", float, m_flNoDrawTimeToGoToSleep)
    DMXELEMENT_UNPACK_FIELD("Sort particles", "1", bool, m_bShouldSort)
    DMXELEMENT_UNPACK_FIELD("batch particle systems", "0", bool, m_bShouldBatch)
    DMXELEMENT_UNPACK_FIELD("view model effect", "0", bool, m_bViewModelEffect)
    DMXELEMENT_UNPACK_FIELD("screen space effect", "0", bool, m_bScreenSpaceEffect)
    DMXELEMENT_UNPACK_FIELD("draw through leafsystem", "1", bool, m_bDrawThroughLeafSystem)
    DMXELEMENT_UNPACK_FIELD("maximum portal recursion depth", "8", int, m_nMaxRecursionDepth)
    DMXELEMENT_UNPACK_FIELD("aggregation radius", "0", float, m_flAggregateRadius)
    DMXELEMENT_UNPACK_FIELD("minimum free particles to aggregate", "0", int, m_nAggregationMinAvailableParticles)
    DMXELEMENT_UNPACK_FIELD("minimum simulation time step", "0", float, m_flMinimumTimeStep)
    DMXELEMENT_UNPACK_FIELD("minimum CPU level", "0", int, m_nMinCPULevel)
    DMXELEMENT_UNPACK_FIELD("minimum GPU level", "0", int, m_nMinGPULevel)
    DMXELEMENT_UNPACK_FIELD("freeze simulation after time", "1000000000", float, m_flStopSimulationAfterTime)
END_DMXELEMENT_UNPACK(CParticleSystemDefinition, particleDefinitionUnpack)

const DmxElementUnpackStructure_t *CParticleSystemMgr::GetParticleSystemDefinitionUnpackStructure()
{
    return particleDefinitionUnpack;
}

void CParticleSystemDefinition::SetupContextData()
{
    CUtlVector<CParticleOperatorInstance *> *lists[] = {
        &m_Operators, &m_Renderers, &m_Initializers, &m_Emitters, &m_ForceGenerators, &m_Constraints
    };
    CUtlVector<size_t> *offsets[] = {
        &m_nOperatorsCtxOffsets, &m_nRenderersCtxOffsets, &m_nInitializersCtxOffsets,
        &m_nEmittersCtxOffsets, &m_nForceGeneratorsCtxOffsets, &m_nConstraintsCtxOffsets
    };
    m_nContextDataSize=0;
    for (int list=0; list<6; ++list)
    {
        for (int index=0; index<lists[list]->Count(); ++index)
        {
            offsets[list]->AddToTail(m_nContextDataSize);
            m_nContextDataSize=(m_nContextDataSize+(*lists[list])[index]->GetRequiredContextBytes()+15)&~size_t(15);
        }
    }
}
