#include "bitmap/psheet.h"
#include "particles/particles.h"
#include "interfaces/interfaces.h"

IMaterial *CParticleSystemDefinition::GetMaterial() const
{
    return m_bIsPrecached ? const_cast<IMaterial *>(static_cast<const IMaterial *>(m_Material)) : nullptr;
}

bool CParticleCollection::ContainsOpaqueCollections()
{
    if (!m_pDef) return false;
    IMaterial *material = nullptr;
    if (m_pDef->m_bIsPrecached) material = m_pDef->m_Material;
    if (material && !material->IsTranslucent()) return true;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        if (child->ContainsOpaqueCollections()) return true;
    return false;
}

void CParticleCollection::LabelTextureUsage()
{
    if (m_pDef)
    {
        IMaterial *material = m_pDef->m_Material;
        m_bUsesPowerOfTwoFrameBufferTexture = g_pMaterialSystem && material &&
            material->NeedsPowerOfTwoFrameBufferTexture(false);
        material = m_pDef->m_Material;
        m_bUsesFullFrameBufferTexture = g_pMaterialSystem && material &&
            material->NeedsFullFrameBufferTexture(false);
    }
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        child->LabelTextureUsage();
}

bool CParticleCollection::ComputeIsTranslucent()
{
    if (!m_pDef) return false;
    IMaterial *material = nullptr;
    if (m_pDef->m_bIsPrecached) material = m_pDef->m_Material;
    if (material && material->IsTranslucent()) return true;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        if (child->m_bIsTranslucent) return true;
    return false;
}

bool CParticleCollection::ComputeIsTwoPass()
{
    return ComputeIsTranslucent() && ContainsOpaqueCollections();
}

bool CParticleCollection::ComputeUsesPowerOfTwoFrameBufferTexture()
{
    if (!m_pDef) return false;
    IMaterial *material = m_pDef->m_Material;
    if (g_pMaterialSystem && material && material->NeedsPowerOfTwoFrameBufferTexture(false))
        return true;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        if (child->m_bAnyUsesPowerOfTwoFrameBufferTexture) return true;
    return false;
}

bool CParticleCollection::ComputeUsesFullFrameBufferTexture()
{
    if (!m_pDef) return false;
    IMaterial *material = m_pDef->m_Material;
    if (g_pMaterialSystem && material && material->NeedsFullFrameBufferTexture(false))
        return true;
    for (CParticleCollection *child = m_Children.m_pHead; child; child = child->m_pNext)
        if (child->m_bAnyUsesFullFrameBufferTexture) return true;
    return false;
}
