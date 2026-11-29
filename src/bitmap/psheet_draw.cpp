#include "bitmap/psheet.h"
#include "materialsystem/imesh.h"

namespace
{
void FrameRect(CMeshBuilder &mesh, int channel, const SequenceSampleTextureCoords_t &coords, bool next)
{
    if (next)
        mesh.TexCoord4f(channel, coords.m_fLeft_U1, coords.m_fTop_V1, coords.m_fRight_U1, coords.m_fBottom_V1);
    else
        mesh.TexCoord4f(channel, coords.m_fLeft_U0, coords.m_fTop_V0, coords.m_fRight_U0, coords.m_fBottom_V0);
}
}

void CSheetExtended::DrawSheet(IMesh *mesh, const Vector &center, float radius, int sequence,
    float age, float speed, bool loop, int secondarySequence, bool overrideSpriteCard)
{
    if (!mesh) return;
    const bool spriteCard = !overrideSpriteCard && m_Material.IsValid() && m_Material->IsSpriteCard();
    const SheetSequenceSample_t *primary = GetSampleForSequence(age, speed, sequence, loop);
    if (!primary) return;
    const SheetSequenceSample_t *secondary = nullptr;
    if (secondarySequence != -1 && IsMaterialDualSequence(m_Material))
        secondary = GetSampleForSequence(age * 0.1f, speed, secondarySequence, loop);

    CMeshBuilder builder;
    builder.Begin(mesh, MATERIAL_QUADS, 1);
    const float corners[4][2] = {{0,0}, {1,0}, {1,1}, {0,1}};
    for (const auto &corner : corners)
    {
        const auto &coords = primary->m_TextureCoordData[0];
        if (spriteCard)
        {
            builder.Position3fv(center.Base());
            FrameRect(builder, 0, coords, false);
            FrameRect(builder, 1, coords, true);
            builder.TexCoord4f(2, primary->m_fBlendFactor, 0, radius, 0);
            builder.TexCoord2f(3, corner[0], corner[1]);
            FrameRect(builder, 4, primary->m_TextureCoordData[1], false);
            if (secondary)
            {
                FrameRect(builder, 5, secondary->m_TextureCoordData[0], false);
                FrameRect(builder, 6, secondary->m_TextureCoordData[0], true);
                builder.TexCoord4f(7, secondary->m_fBlendFactor, 0, 0, 0);
            }
        }
        else
        {
            builder.Position3f(center.x + (corner[0] ? radius : -radius),
                center.y + (corner[1] ? radius : -radius), center.z);
            builder.TexCoord2f(0, corner[0] ? coords.m_fRight_U0 : coords.m_fLeft_U0,
                corner[1] ? coords.m_fBottom_V0 : coords.m_fTop_V0);
        }
        builder.Color4ub(255, 255, 255, 255);
        builder.AdvanceVertex();
    }
    builder.End();
    mesh->Draw();
}
