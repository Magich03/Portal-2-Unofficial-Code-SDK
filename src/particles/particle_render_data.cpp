#include <algorithm>
#include <cmath>
#include "mathlib/vmatrix.h"
#include "particle_render_data.h"
#include <cstring>
#include <cstdint>
#include <type_traits>
#include "bitmap/psheet.h"

void SpriteRenderInfo_t::Init(CParticleCollection *particles,int vertexOffset,float ageScale,float ageScale2,CSheet *sheet)
{
    m_pParticles=particles;
    m_pXYZ=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_XYZ,&m_nXYZStride);
    m_pRot=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_ROTATION,&m_nRotStride);
    m_pYaw=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_YAW,&m_nYawStride);
    m_pRGB=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,&m_nRGBStride);
    m_pCreationTimeStamp=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,&m_nCreationTimeStride);
    m_pSequenceNumber=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER,&m_nSequenceStride);
    m_pSequence1Number=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER1,&m_nSequence1Stride);
    m_flAgeScale=ageScale;m_flAgeScale2=ageScale2;
    m_pSheet=sheet;m_nVertexOffset=vertexOffset;
}

void C4VInterpolatedAttributeIterator::Init(int attribute,CParticleCollection *particles)
{
    m_pData=particles->Get4VAttributePtr(attribute,&m_nStride);
    m_nOldDataOffset=m_nStride?static_cast<int>(particles->m_PreviousFrameAttributes.ByteAddress(attribute)-
        particles->m_ParticleAttributes.ByteAddress(attribute)):0;
}

template<bool Interpolate,class Output=ParticleFullRenderData_SIMD_View,class View=ParticleFullRenderData_Scalar_View>
static void FillExtendedParticleList(CParticleCollection *particles,Vector camera,
    const CParticleVisibilityData &visibility,bool sorted,void *buffer,View **pointers)
{
    using Scalar=typename std::conditional<Interpolate,CM128InterpolatedAttributeIterator,CM128AttributeIterator>::type;
    using Triple=typename std::conditional<Interpolate,C4VInterpolatedAttributeIterator,C4VAttributeIterator>::type;
    Triple position(0,particles),color(6,particles);
    Scalar alpha(7,particles),alpha2(16,particles),radius(3,particles),rotation(4,particles),yaw(12,particles);
    CM128AttributeIterator creation(8,particles),sequence(9,particles),sequence2(13,particles);
    Triple glow;CM128AttributeIterator glowAlpha;C4VAttributeIterator normal;
    if constexpr(std::is_same_v<Output,ParticleRenderDataWithOutlineInformation_SIMD_View>)
    {glow.Init(22,particles);glowAlpha.Init(23,particles);}
    if constexpr(std::is_same_v<Output,ParticleRenderDataWithNormal_SIMD_View>)normal.Init(21,particles);
    size_t secondStride;particles->GetM128AttributePtr(13,&secondStride);
    const fltx4 fraction=ReplicateX4(Interpolate?(particles->m_flTargetDrawTime-particles->m_flPrevSimTime)/
        (particles->m_flCurTime-particles->m_flPrevSimTime):0.0f);
    const fltx4 time=Interpolate?ReplicateX4(particles->m_flTargetDrawTime):particles->m_fl4CurTime;
    const fltx4 magic=ReplicateX4(8388608.0f),byteScale=ReplicateX4(255.0f);
    auto *output=static_cast<Output*>(buffer);
    const int padded=MAX(4,(particles->m_nActiveParticles+3)&~3);
    for(int first=0;first<padded;first+=4,++output)
    {
        for(int lane=0;lane<4;++lane)pointers[first+lane]=reinterpret_cast<View*>(reinterpret_cast<unsigned char*>(output)+lane*sizeof(float));
        output->m_fl4XYZ.x=position.X(fraction);output->m_fl4XYZ.y=position.Y(fraction);output->m_fl4XYZ.z=position.Z(fraction);
        fltx4 effectiveAlpha=MulSIMD(alpha(fraction),alpha2(fraction)),effectiveRadius=radius(fraction);
        if(visibility.m_bUseVisibility)
        {
            effectiveAlpha=MulSIMD(effectiveAlpha,ReplicateX4(visibility.m_flAlphaVisibility));
            effectiveAlpha=MinSIMD(ReplicateX4(1.0f),effectiveAlpha);
            effectiveAlpha=MaxSIMD(ReplicateX4(0.0f),effectiveAlpha);
            effectiveRadius=MulSIMD(effectiveRadius,ReplicateX4(visibility.m_flRadiusVisibility));
        }
        output->m_fl4Alpha=AddSIMD(MulSIMD(effectiveAlpha,byteScale),magic);
        const fltx4 created=creation(fraction);
        if constexpr(Interpolate)
            output->m_fl4Alpha=AndSIMD(output->m_fl4Alpha,CmpLtSIMD(created,ReplicateX4(particles->m_flPrevSimTime)));
        output->m_fl4Red=AddSIMD(MulSIMD(color.X(fraction),byteScale),magic);
        output->m_fl4Green=AddSIMD(MulSIMD(color.Y(fraction),byteScale),magic);
        output->m_fl4Blue=AddSIMD(MulSIMD(color.Z(fraction),byteScale),magic);
        output->m_fl4Radius=effectiveRadius;output->m_fl4AnimationTimeValue=SubSIMD(time,created);
        const fltx4 sequences=secondStride?AddSIMD(MulSIMD(sequence2(fraction),ReplicateX4(256.0f)),sequence(fraction)):sequence(fraction);
        output->m_fl4SequenceID=AddSIMD(sequences,magic);
        output->m_fl4Rotation=rotation(fraction);output->m_fl4Yaw=yaw(fraction);
        if constexpr(std::is_same_v<Output,ParticleRenderDataWithOutlineInformation_SIMD_View>)
        {
            // Native interpolates glow RGB, but takes glow alpha from the
            // current frame. These are raw floats, not packed color bytes.
            output->SetARGB2(glow.X(fraction),glow.Y(fraction),glow.Z(fraction),glowAlpha(fraction));
            ++glow;++glowAlpha;
        }
        if constexpr(std::is_same_v<Output,ParticleRenderDataWithNormal_SIMD_View>)
        {output->SetNormal(normal.X(fraction),normal.Y(fraction),normal.Z(fraction));++normal;}
        if(sorted)
        {
            const fltx4 x=SubSIMD(output->m_fl4XYZ.x,ReplicateX4(camera.x)),y=SubSIMD(output->m_fl4XYZ.y,ReplicateX4(camera.y)),z=SubSIMD(output->m_fl4XYZ.z,ReplicateX4(camera.z));
            output->m_fl4SortKey=AddSIMD(AddSIMD(MulSIMD(z,z),MulSIMD(y,y)),MulSIMD(x,x));
        }
        ++position;++color;++alpha;++alpha2;++radius;++rotation;++yaw;++creation;++sequence;++sequence2;
    }
}

int GenerateExtendedSortedIndexList(Vector camera,Vector *,CParticleVisibilityData *visibility,
    CParticleCollection *particles,bool sorted,void *buffer,ParticleFullRenderData_Scalar_View **pointers)
{
    // Native full-view specialization ignores camera-forward culling.
    if(particles->IsUsingInterpolatedRendering())FillExtendedParticleList<true>(particles,camera,*visibility,sorted,buffer,pointers);
    else FillExtendedParticleList<false>(particles,camera,*visibility,sorted,buffer,pointers);
    const int count=particles->m_nActiveParticles;
    if(sorted)std::sort(pointers,pointers+count,[](const auto *a,const auto *b){return a->m_nSortKey<b->m_nSortKey;});
    return count;
}

template<class Output,class View>
static View **GetExtendedParticleList(CParticleCollection *particles,
    IMatRenderContext *context,bool sorted,int *count,CParticleVisibilityData *visibility)
{
    // Like the native list, the returned pointers remain valid until the next
    // full-view list generation. Each SIMD block contains four scalar views.
    static Output records[(MAX_PARTICLES_IN_A_SYSTEM+3)/4+1];
    static View *pointers[MAX_PARTICLES_IN_A_SYSTEM+4];
    Vector camera;context->GetWorldSpaceCameraPosition(&camera);
    sorted=sorted&&particles->m_pDef->m_bShouldSort;
    if(particles->IsUsingInterpolatedRendering())FillExtendedParticleList<true,Output,View>(particles,camera,*visibility,sorted,records,pointers);
    else FillExtendedParticleList<false,Output,View>(particles,camera,*visibility,sorted,records,pointers);
    *count=particles->m_nActiveParticles;
    if(sorted)std::sort(pointers,pointers+*count,[](const auto *a,const auto *b){return a->m_nSortKey<b->m_nSortKey;});
    return pointers+*count;
}

ParticleFullRenderData_Scalar_View **GetExtendedRenderList(CParticleCollection *particles,
    IMatRenderContext *context,bool sorted,int *count,CParticleVisibilityData *visibility)
{return GetExtendedParticleList<ParticleFullRenderData_SIMD_View,ParticleFullRenderData_Scalar_View>(particles,context,sorted,count,visibility);}

ParticleRenderDataWithOutlineInformation_Scalar_View **GetExtendedRenderListWithPerParticleGlow(CParticleCollection *particles,
    IMatRenderContext *context,bool sorted,int *count,CParticleVisibilityData *visibility)
{return GetExtendedParticleList<ParticleRenderDataWithOutlineInformation_SIMD_View,ParticleRenderDataWithOutlineInformation_Scalar_View>(particles,context,sorted,count,visibility);}

ParticleRenderDataWithNormal_Scalar_View **GetExtendedRenderListWithNormals(CParticleCollection *particles,
    IMatRenderContext *context,bool sorted,int *count,CParticleVisibilityData *visibility)
{return GetExtendedParticleList<ParticleRenderDataWithNormal_SIMD_View,ParticleRenderDataWithNormal_Scalar_View>(particles,context,sorted,count,visibility);}

static uint32_t RenderFloatBits(float value)
{ uint32_t bits;std::memcpy(&bits,&value,sizeof(bits));return bits; }

static bool AppendOrdinaryParticleSprite(SpriteRenderInfo_t &info,const ParticleRenderData_t &record,
    const Vector &camera,const Vector &forward,const Vector &right,bool zAligned,CMeshBuilder &builder)
{
    if(!record.m_nAlpha)return false;
    const int block=record.m_nIndex/4,lane=record.m_nIndex&3;
    const auto attribute=[&](const fltx4 *base,size_t stride)
    {return reinterpret_cast<const float*>(base+block*stride)+lane;};
    const float *xyz=attribute(info.m_pXYZ,info.m_nXYZStride);
    const Vector position(xyz[0],xyz[4],xyz[8]),delta=position-camera;
    const float radius=record.m_flRadius;
    const float distanceSquared=zAligned?(delta.x*delta.x+delta.y*delta.y)+delta.z*delta.z:
        (delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x;
    if(!(radius*.5f<=std::sqrt(distanceSquared)))return false;
    const float rotation=-*attribute(info.m_pRot,info.m_nRotStride);
    const float sine=std::sin(rotation),cosine=std::cos(rotation);
    Vector4D rectangle(0,0,1,1);
    if(info.m_pSheet)
    {
        const float sequence=*attribute(info.m_pSequenceNumber,info.m_nSequenceStride);
        if(!std::isfinite(sequence)||double(sequence)<-2147483648.0||double(sequence)>=2147483648.0)return false;
        const float age=info.m_pParticles->m_flCurTime-*attribute(info.m_pCreationTimeStamp,info.m_nCreationTimeStride);
        const auto *sample=GetParticleSheetSample(info.m_pSheet,age,info.m_flAgeScale,static_cast<int>(sequence));
        if(!sample)return false;
        const auto &uv=sample->m_TextureCoordData[0];
        rectangle.Init(uv.m_fLeft_U0,uv.m_fTop_V0,uv.m_fRight_U0,uv.m_fBottom_V0);
    }
    const Vector u=forward*radius,v=right*radius;
    const float alongU[]={cosine-sine,sine+cosine,sine-cosine,-cosine-sine};
    const float alongV[]={-cosine-sine,cosine-sine,sine+cosine,sine-cosine};
    Vector side;
    if(zAligned)
    {
        // Native mode crosses world Z with the camera position, not the
        // particle-to-camera delta. Preserve this even away from the origin.
        side.Init(camera.z*0.0f-camera.y,camera.x-camera.z*0.0f,camera.y*0.0f-camera.x*0.0f);
        VectorNormalize(side);side*=radius;
    }
    const float horizontal[]={-cosine-sine,sine-cosine,sine+cosine,cosine-sine};
    const float vertical[]={sine-cosine,sine+cosine,cosine-sine,-cosine-sine};
    const float *color=attribute(info.m_pRGB,info.m_nRGBStride);
    const auto pack=[](float value){return static_cast<unsigned char>(RenderFloatBits(value*255.0f+8388608.0f));};
    for(int i=0;i<4;++i)
    {
        Vector corner;
        if(zAligned)
        {
            corner.x=side.x*horizontal[i]+position.x;
            corner.y=side.y*horizontal[i]+position.y;
            corner.z=vertical[i]*radius+side.z*horizontal[i]+position.z;
        }
        else corner=v*alongV[i]+u*alongU[i]+position;
        builder.Position3fv(corner.Base());builder.Color4ub(pack(color[0]),pack(color[4]),pack(color[8]),record.m_nAlpha);
        builder.TexCoord2f(0,(i<2)!=zAligned?rectangle.z:rectangle.x,(i==0||i==3)?rectangle.w:rectangle.y);
        builder.AdvanceVertex();
    }
    for(int index:{0,1,2,0,2,3})builder.FastIndex(info.m_nVertexOffset+index);
    info.m_nVertexOffset+=4;
    return true;
}

bool AppendOrientedParticleSprite(SpriteRenderInfo_t &info,const ParticleRenderData_t &record,
    const Vector &camera,const Vector &forward,const Vector &right,CMeshBuilder &builder)
{return AppendOrdinaryParticleSprite(info,record,camera,forward,right,false,builder);}

bool AppendZAlignedParticleSprite(SpriteRenderInfo_t &info,const ParticleRenderData_t &record,
    const Vector &camera,CMeshBuilder &builder)
{return AppendOrdinaryParticleSprite(info,record,camera,Vector(0,0,0),Vector(0,0,0),true,builder);}

static bool DrawOrdinaryParticleSpriteBatches(CParticleCollection *particles,const ParticleRenderData_t *end,
    int count,int orientationCP,float animationRate,CSheet *sheet,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation,bool zAligned)
{
    if(count<=0)return true;
    context->Bind(material,nullptr);
    Vector camera;context->GetWorldSpaceCameraPosition(&camera);
    Vector forward(1,0,0),right(0,-1,0);
    if(!zAligned&&orientationCP>=0)
    {
        const auto &point=particles->ControlPoint(orientationCP);
        forward=point.m_ForwardVector;right=point.m_RightVector;
    }
    const int vertices=context->GetMaxVerticesToRender(material);
    const int indices=context->GetMaxIndicesToRender();
    const int capacity=MIN(16384,MIN(vertices/4,indices/6));
    if(capacity<1)return false;
    SpriteRenderInfo_t info;info.Init(particles,0,animationRate*512.0f,0,sheet);
    while(count>0)
    {
        const int batch=MIN(count,capacity);
        IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
        CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,batch*4,batch*6);
        info.m_nVertexOffset=0;
        for(int i=0;i<batch;++i)AppendOrdinaryParticleSprite(info,*--end,camera,forward,right,zAligned,builder);
        builder.End();mesh->DrawModulated(modulation);count-=batch;
    }
    return true;
}

bool DrawOrientedParticleSpriteBatches(CParticleCollection *particles,const ParticleRenderData_t *end,
    int count,int orientationCP,float animationRate,CSheet *sheet,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation)
{return DrawOrdinaryParticleSpriteBatches(particles,end,count,orientationCP,animationRate,sheet,material,context,modulation,false);}

bool DrawZAlignedParticleSpriteBatches(CParticleCollection *particles,const ParticleRenderData_t *end,
    int count,float animationRate,CSheet *sheet,IMaterial *material,IMatRenderContext *context,const Vector4D &modulation)
{return DrawOrdinaryParticleSpriteBatches(particles,end,count,-1,animationRate,sheet,material,context,modulation,true);}

static bool AppendCameraFacingSpriteData(const ParticleFullRenderData_Scalar_View &record,
    const matrix3x4_t &view,int sequence,float ageScale,bool animateAsFPS,CSheet *sheet,
    CMeshBuilder &builder,int vertexOffset)
{
    if(!record.m_nAlpha)return false;
    Vector center;
    for(int axis=0;axis<3;++axis)
        center[axis]=((view[axis][1]*record.m_flY+view[axis][0]*record.m_flX)+view[axis][2]*record.m_flZ)+view[axis][3];
    // Native code rejects a nonfinite transformed X; it does not add the
    // ordinary oriented mode's camera-distance test here.
    if(!std::isfinite(center.x))return false;
    Vector4D rectangle(0,0,1,1);
    if(sheet)
    {
        if(sequence<0||sequence>=sheet->m_SheetInfo.Count())return false;
        if(animateAsFPS)ageScale/=sheet->m_SheetInfo[sequence].m_flFrameSpan;
        const auto *sample=GetParticleSheetSample(sheet,record.m_flAnimationTimeValue,ageScale,sequence);
        if(!sample)return false;
        const auto &uv=sample->m_TextureCoordData[0];
        rectangle.Init(uv.m_fLeft_U0,uv.m_fTop_V0,uv.m_fRight_U0,uv.m_fBottom_V0);
    }
    const float sine=std::sin(record.m_flRotation),cosine=std::cos(record.m_flRotation);
    const float x[]={sine-cosine,-cosine-sine,cosine-sine,sine+cosine};
    const float y[]={-sine-cosine,cosine-sine,sine+cosine,sine-cosine};
    for(int i=0;i<4;++i)
    {
        builder.Position3f(x[i]*record.m_flRadius+center.x,y[i]*record.m_flRadius+center.y,center.z);
        builder.Color4ub(record.m_nRed,record.m_nGreen,record.m_nBlue,record.m_nAlpha);
        builder.TexCoord2f(0,i<2?rectangle.x:rectangle.z,(i==0||i==3)?rectangle.w:rectangle.y);
        builder.AdvanceVertex();
    }
    for(int index:{0,1,2,0,2,3})builder.FastIndex(vertexOffset+index);
    return true;
}

bool AppendCameraFacingParticleSprite(const ParticleFullRenderData_Scalar_View &record,
    const matrix3x4_t &view,float animationRate,bool animateAsFPS,CSheet *sheet,
    CMeshBuilder &builder,int vertexOffset)
{return AppendCameraFacingSpriteData(record,view,record.m_nSequenceID,animationRate*512.0f,animateAsFPS,sheet,builder,vertexOffset);}

bool AppendLifetimeCameraFacingParticleSprite(CParticleCollection *particles,const ParticleRenderData_t &record,
    const matrix3x4_t &view,CMeshBuilder &builder,int vertexOffset)
{
    if(!record.m_nAlpha)return false;
    const int index=record.m_nIndex;
    const float *position=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,index);
    const float *color=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,index);
    ParticleFullRenderData_Scalar_View data{};
    data.m_flX=position[0];data.m_flY=position[4];data.m_flZ=position[8];
    data.m_flRadius=record.m_flRadius;data.m_nAlpha=record.m_nAlpha;
    const auto pack=[](float value){return static_cast<uint8>(RenderFloatBits(value*255.0f+8388608.0f));};
    data.m_nRed=pack(color[0]);data.m_nGreen=pack(color[4]);data.m_nBlue=pack(color[8]);
    data.m_flRotation=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ROTATION,index);
    data.m_flAnimationTimeValue=particles->m_flCurTime-*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,index);
    int sequence=0;float ageScale=0;
    if(particles->m_Sheet)
    {
        const float value=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER,index);
        if(!std::isfinite(value)||double(value)<-2147483648.0||double(value)>=2147483648.0)return false;
        sequence=static_cast<int>(value);
        const float lifetime=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_LIFE_DURATION,index);
        if(lifetime>0)ageScale=(1.0f/lifetime)*512.0f;
    }
    return AppendCameraFacingSpriteData(data,view,sequence,ageScale,false,particles->m_Sheet,builder,vertexOffset);
}

template<class Append>
static bool DrawCameraSpriteBatches(int count,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation,Append append)
{
    if(count<=0)return true;
    context->Bind(material,nullptr);
    const int vertices=context->GetMaxVerticesToRender(material);
    const int indices=context->GetMaxIndicesToRender();
    const int capacity=MIN(16384,MIN(vertices/4,indices/6));
    if(capacity<1)return false;
    VMatrix view;context->GetMatrix(MATERIAL_VIEW,&view);
    context->EnableUserClipTransformOverride(true);context->UserClipTransform(view);
    context->MatrixMode(MATERIAL_VIEW);context->PushMatrix();context->LoadIdentity();
    while(count>0)
    {
        const int batch=MIN(count,capacity);
        IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
        CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,batch*4,batch*6);
        int emitted=0;
        for(int i=0;i<batch;++i)
            if(append(view.As3x4(),builder,emitted*4))++emitted;
        builder.End();mesh->DrawModulated(modulation);count-=batch;
    }
    context->EnableUserClipTransformOverride(false);
    context->MatrixMode(MATERIAL_VIEW);context->PopMatrix();
    return true;
}

bool DrawCameraFacingParticleSpriteBatches(const ParticleFullRenderData_Scalar_View *const *end,
    int count,float animationRate,bool animateAsFPS,CSheet *sheet,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation)
{
    return DrawCameraSpriteBatches(count,material,context,modulation,
        [&](const matrix3x4_t &view,CMeshBuilder &builder,int offset)
        {return AppendCameraFacingParticleSprite(**--end,view,animationRate,animateAsFPS,sheet,builder,offset);});
}

bool DrawLifetimeCameraFacingParticleSpriteBatches(CParticleCollection *particles,
    const ParticleRenderData_t *end,int count,IMaterial *material,
    IMatRenderContext *context,const Vector4D &modulation)
{
    return DrawCameraSpriteBatches(count,material,context,modulation,
        [&](const matrix3x4_t &view,CMeshBuilder &builder,int offset)
        {return AppendLifetimeCameraFacingParticleSprite(particles,*--end,view,builder,offset);});
}

static bool AppendSpriteCardData(const ParticleFullRenderData_Scalar_View &record,int sequence,
    SpriteRenderInfo_t &info,bool fps,bool dualSequence,const Vector4D *outline,const Vector *normal,CMeshBuilder &builder)
{
    if(!record.m_nAlpha)return false;
    SheetSequenceSample_t defaultSample{};
    for(auto &uv:defaultSample.m_TextureCoordData)
    {uv.m_fRight_U0=uv.m_fBottom_V0=uv.m_fRight_U1=uv.m_fBottom_V1=1;}
    defaultSample.m_fBlendFactor=1;
    const auto sample=[&](int sequence,float scale)->const SheetSequenceSample_t*
    {
        if(!info.m_pSheet)return &defaultSample;
        if(sequence<0||sequence>=info.m_pSheet->m_SheetInfo.Count())return nullptr;
        if(fps)scale/=info.m_pSheet->m_SheetInfo[sequence].m_flFrameSpan;
        return GetParticleSheetSample(info.m_pSheet,record.m_flAnimationTimeValue,scale,sequence);
    };
    const auto *first=sample(sequence,info.m_flAgeScale);
    const auto *second=dualSequence?sample(record.m_nSequenceID1,info.m_flAgeScale2):nullptr;
    if(!first||(dualSequence&&!second))return false;
    const float corners[4][2]={{0,0},{1,0},{1,1},{0,1}};
    for(int i=0;i<4;++i)
    {
        builder.Position3f(record.m_flX,record.m_flY,record.m_flZ);
        builder.Color4ub(record.m_nRed,record.m_nGreen,record.m_nBlue,record.m_nAlpha);
        const auto &uv=first->m_TextureCoordData[0],&image2=first->m_TextureCoordData[1];
        builder.TexCoord4f(0,uv.m_fLeft_U0,uv.m_fTop_V0,uv.m_fRight_U0,uv.m_fBottom_V0);
        builder.TexCoord4f(1,uv.m_fLeft_U1,uv.m_fTop_V1,uv.m_fRight_U1,uv.m_fBottom_V1);
        builder.TexCoord4f(2,first->m_fBlendFactor,record.m_flRotation,record.m_flRadius,record.m_flYaw);
        builder.TexCoord2fv(3,corners[i]);
        builder.TexCoord4f(4,image2.m_fLeft_U0,image2.m_fTop_V0,image2.m_fRight_U0,image2.m_fBottom_V0);
        if(dualSequence)
        {
            const auto &uv2=second->m_TextureCoordData[0];
            builder.TexCoord4f(5,uv2.m_fLeft_U0,uv2.m_fTop_V0,uv2.m_fRight_U0,uv2.m_fBottom_V0);
            builder.TexCoord4f(6,uv2.m_fLeft_U1,uv2.m_fTop_V1,uv2.m_fRight_U1,uv2.m_fBottom_V1);
            builder.TexCoord4f(7,second->m_fBlendFactor,0,0,0);
        }
        else if(outline)builder.TexCoord4fv(5,outline->Base());
        else if(normal)builder.TexCoord3fv(5,normal->Base());
        builder.AdvanceVertex();
    }
    for(int index:{0,1,2,0,2,3})builder.FastIndex(info.m_nVertexOffset+index);
    info.m_nVertexOffset+=4;return true;
}

bool AppendParticleSpriteCard(const ParticleFullRenderData_Scalar_View &record,
    SpriteRenderInfo_t &info,bool fps,bool dualSequence,CMeshBuilder &builder)
{return AppendSpriteCardData(record,record.m_nSequenceID,info,fps,dualSequence,nullptr,nullptr,builder);}

bool AppendParticleSpriteCard(const ParticleRenderDataWithOutlineInformation_Scalar_View &record,
    SpriteRenderInfo_t &info,bool fps,CMeshBuilder &builder)
{
    const Vector4D outline(record.m_flRed2,record.m_flGreen2,record.m_flBlue2,record.m_flAlpha2);
    return AppendSpriteCardData(record,record.m_nSequenceID,info,fps,false,&outline,nullptr,builder);
}

bool AppendParticleSpriteCard(const ParticleRenderDataWithNormal_Scalar_View &record,
    SpriteRenderInfo_t &info,bool fps,CMeshBuilder &builder)
{
    const Vector normal(record.m_flNormalX,record.m_flNormalY,record.m_flNormalZ);
    return AppendSpriteCardData(record,record.m_nSequenceID,info,fps,false,nullptr,&normal,builder);
}

bool AppendUnsortedParticleSpriteCard(SpriteRenderInfo_t &info,int particleIndex,
    const ParticleRenderData_t &record,bool fps,CMeshBuilder &builder)
{
    if(!record.m_nAlpha)return false;
    const int block=particleIndex/4,lane=particleIndex&3;
    const auto attribute=[&](const fltx4 *base,size_t stride)
    {return reinterpret_cast<const float*>(base+block*stride)+lane;};
    const float *xyz=attribute(info.m_pXYZ,info.m_nXYZStride);
    const float *rgb=attribute(info.m_pRGB,info.m_nRGBStride);
    ParticleFullRenderData_Scalar_View data{};
    data.m_flX=xyz[0];data.m_flY=xyz[4];data.m_flZ=xyz[8];
    const auto pack=[](float value){return static_cast<uint8>(RenderFloatBits(value*255.0f+8388608.0f));};
    data.m_nRed=pack(rgb[0]);data.m_nGreen=pack(rgb[4]);data.m_nBlue=pack(rgb[8]);
    data.m_nAlpha=record.m_nAlpha;data.m_flRadius=record.m_flRadius;
    data.m_flRotation=*attribute(info.m_pRot,info.m_nRotStride);
    data.m_flYaw=*attribute(info.m_pYaw,info.m_nYawStride);
    int sequence=0;
    if(info.m_pSheet)
    {
        const float value=*attribute(info.m_pSequenceNumber,info.m_nSequenceStride);
        if(!std::isfinite(value)||double(value)<-2147483648.0||double(value)>=2147483648.0)return false;
        sequence=static_cast<int>(value);
        data.m_flAnimationTimeValue=info.m_pParticles->m_flCurTime-*attribute(info.m_pCreationTimeStamp,info.m_nCreationTimeStride);
    }
    return AppendSpriteCardData(data,sequence,info,fps,false,nullptr,nullptr,builder);
}

template<class View>
static bool DrawSpriteCardList(CParticleCollection *particles,View **end,int count,
    bool dualSequence,float animationRate,float secondAnimationRate,bool fps,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,CCachedParticleBatches *cache)
{
    if(count<=0)return true;
    context->Bind(material,nullptr);
    const int vertices=context->GetMaxVerticesToRender(material),indices=context->GetMaxIndicesToRender();
    const int capacity=MIN(16384,MIN(vertices/4,indices/6));
    if(capacity<1)return false;
    if(cache&&cache->GetCachedRenderListCount()!=count)
    {cache->ClearBatches();cache->SetCachedRenderListCount(count);}
    SpriteRenderInfo_t info;info.Init(particles,0,animationRate*512.0f,secondAnimationRate*512.0f,particles->m_Sheet);
    int batchIndex=0;
    while(count>0)
    {
        const int batch=MIN(count,capacity);
        IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
        auto *cached=cache?cache->GetCachedBatch(batchIndex):nullptr;
        if(cached)
        {
            mesh->ReconstructFromCachedPerFrameMeshData(cached);
            // Advance the correct typed list by visited particles, including
            // transparent entries which have no cached vertices.
            end-=batch;
        }
        else
        {
            CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,batch*4,batch*6);info.m_nVertexOffset=0;
            for(int i=0;i<batch;++i)
            {
                if constexpr(std::is_same_v<View,ParticleFullRenderData_Scalar_View>)
                    AppendParticleSpriteCard(**--end,info,fps,dualSequence,builder);
                else AppendParticleSpriteCard(**--end,info,fps,builder);
            }
            builder.End();
            if(cache&&batchIndex<MAX_CACHED_PARTICLE_BATCHES)cache->SetCachedBatch(batchIndex,mesh->GetCachedPerFrameMeshData());
        }
        Vector minimum,maximum;particles->GetBounds(&minimum,&maximum);
        const VMatrix bounds(minimum.x,minimum.y,minimum.z,0,maximum.x,maximum.y,maximum.z,0,
            0,0,0,0,0,0,0,0);
        context->MatrixMode(MATERIAL_MATRIX_UNUSED0);context->LoadMatrix(bounds);
        mesh->DrawModulated(modulation);count-=batch;++batchIndex;
    }
    return true;
}

bool DrawParticleSpriteCardBatches(CParticleCollection *particles,ParticleSpriteCardMode mode,
    CParticleVisibilityData *visibility,float animationRate,float secondAnimationRate,bool fps,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,CCachedParticleBatches *cache)
{
    int count;
    if(mode==ParticleSpriteCardMode::Outline)
    {
        auto **end=GetExtendedRenderListWithPerParticleGlow(particles,context,true,&count,visibility);
        return DrawSpriteCardList(particles,end,count,false,animationRate,secondAnimationRate,fps,material,context,modulation,cache);
    }
    if(mode==ParticleSpriteCardMode::Normal)
    {
        auto **end=GetExtendedRenderListWithNormals(particles,context,true,&count,visibility);
        return DrawSpriteCardList(particles,end,count,false,animationRate,secondAnimationRate,fps,material,context,modulation,cache);
    }
    auto **end=GetExtendedRenderList(particles,context,true,&count,visibility);
    return DrawSpriteCardList(particles,end,count,mode==ParticleSpriteCardMode::DualSequence,
        animationRate,secondAnimationRate,fps,material,context,modulation,cache);
}

void GenerateParticleRenderData(CParticleCollection *particles,ParticleRenderData_t *out,
    const Vector &camera,const Vector *forward,const CParticleVisibilityData &visibility,bool distanceKeys)
{
    uint32_t carry[4]={0,0,0,0};
    const int padded=MAX(4,(particles->m_nActiveParticles+3)&~3);
    for(int block=0;block<padded;block+=4)
    {
        for(int lane=0;lane<4;++lane)
        {
            const int i=block+lane;
            float alpha=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,i)*
                *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA2,i);
            float radius=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,i);
            if(visibility.m_bUseVisibility)
            {
                alpha*=visibility.m_flAlphaVisibility;
                radius*=visibility.m_flRadiusVisibility;
                alpha=alpha>1?1:alpha;alpha=alpha<0?0:alpha;
            }
            const float packed=alpha*255.0f+8388608.0f;
            uint32_t alphaBits=RenderFloatBits(packed),key=carry[lane];
            if(distanceKeys || forward)
            {
                const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,i);
                const float x=p[0]-camera.x,y=p[4]-camera.y,z=p[8]-camera.z;
                if(distanceKeys)key=RenderFloatBits((z*z+y*y)+x*x);
                if(forward && !(0.0f<=((z*forward->z+y*forward->y)+x*forward->x)))alphaBits=0;
            }
            const uint32_t record[4]={key,RenderFloatBits(8388608.0f+float(i))&0xffffu,RenderFloatBits(radius),alphaBits};
            std::memcpy(out+i,record,sizeof(record));
        }
        // The unsorted native shuffle retains its first record for the next
        // block's unused sort-key lanes. Preserve it for byte-level compatibility.
        if(!distanceKeys)std::memcpy(carry,out+block,sizeof(carry));
    }
}

static void SortParticleRenderData(ParticleRenderData_t *out,int count)
{
    // Native sorting compares the key's signed integer representation.
    std::sort(out,out+count,[](const ParticleRenderData_t &a,const ParticleRenderData_t &b)
    {
        int32_t left,right;std::memcpy(&left,&a.m_flSortKey,4);std::memcpy(&right,&b.m_flSortKey,4);
        return left<right;
    });
}

int CParticleCollection::GenerateSortedIndexList(ParticleRenderData_t *out,Vector camera,
    CParticleVisibilityData *visibility,bool sorted)
{
    GenerateParticleRenderData(this,out,camera,nullptr,*visibility,sorted);
    if(sorted)SortParticleRenderData(out,m_nActiveParticles);
    return m_nActiveParticles;
}

int CParticleCollection::GenerateCulledSortedIndexList(ParticleRenderData_t *out,Vector camera,Vector forward,
    CParticleVisibilityData *visibility,bool sorted)
{
    GenerateParticleRenderData(this,out,camera,&forward,*visibility,sorted);
    if(sorted)SortParticleRenderData(out,m_nActiveParticles);
    return m_nActiveParticles;
}

const ParticleRenderData_t *CParticleCollection::GetRenderList(IMatRenderContext *context,bool sorted,
    int *count,CParticleVisibilityData *visibility)
{
    // Native renderers consume this shared scratch list backwards from its end.
    static ParticleRenderData_t records[MAX_PARTICLES_IN_A_SYSTEM+4];
    if(sorted)sorted=m_pDef->m_bShouldSort;
    Vector camera;context->GetWorldSpaceCameraPosition(&camera);
    const bool inside=camera.x>=m_MinBounds.x && camera.x<=m_MaxBounds.x &&
        camera.y>=m_MinBounds.y && camera.y<=m_MaxBounds.y &&
        camera.z>=m_MinBounds.z && camera.z<=m_MaxBounds.z;
    if(inside)
    {
        Vector forward,right,up;context->GetWorldSpaceCameraVectors(&forward,&right,&up);
        *count=GenerateCulledSortedIndexList(records,camera,forward,visibility,sorted);
    }
    else *count=GenerateSortedIndexList(records,camera,visibility,sorted);
    return records+*count;
}

// This helper is shared by native renderers. Equal range endpoints disable
// their input, rather than turning the range into a step function.
static float VisibilityUnitRange(float value,float low,float high)
{
    if(low==high)return value-high>=0.0f?1.0f:0.0f;
    float unit=(value-low)/(high-low);
    if(unit<0.0f)unit=0.0f;
    if(unit>1.0f)unit=1.0f;
    return unit;
}

void SetupParticleVisibility(CParticleCollection *particles,CParticleVisibilityData *visibility,
    const CParticleVisibilityInputs &inputs,int *queryHandle,IMatRenderContext *context)
{
    float amount=1.0f;
    if(inputs.m_nCPin>=0)
    {
        const Vector position=particles->GetControlPointAtCurrentTime(inputs.m_nCPin);
        if(inputs.m_flInputMin!=inputs.m_flInputMax)
        {
            amount=g_pParticleSystemMgr->Query()->GetPixelVisibility(queryHandle,position,inputs.m_flProxyRadius);
            // The native helper remaps the proxy radius, not the query result.
            amount*=VisibilityUnitRange(inputs.m_flProxyRadius,inputs.m_flInputMin,inputs.m_flInputMax);
        }
        if(inputs.m_flDotInputMin!=inputs.m_flDotInputMax)
        {
            Vector origin;particles->GetControlPointAtTime(inputs.m_nCPin,particles->m_flCurTime,&origin);
            const Vector eye=g_pParticleSystemMgr->Query()->GetCurrentViewOrigin();
            Vector direction=origin-eye;
            const float length=std::sqrt((direction.x*direction.x+direction.y*direction.y)+direction.z*direction.z);
            direction*=1.0f/(length+1.1920928955078125e-7f);
            const Vector &forward=particles->ControlPoint(inputs.m_nCPin).m_ForwardVector;
            const float dot=(direction.y*forward.y+direction.x*forward.x)+direction.z*forward.z;
            amount*=VisibilityUnitRange(dot,inputs.m_flDotInputMin,inputs.m_flDotInputMax);
        }
        if(inputs.m_flDistanceInputMin!=inputs.m_flDistanceInputMax)
        {
            Vector camera;
            if(particles->m_pDef->IsScreenSpaceEffect())
            {
                context->MatrixMode(MATERIAL_VIEW);context->PopMatrix();
                context->MatrixMode(MATERIAL_PROJECTION);context->PopMatrix();
                context->GetWorldSpaceCameraPosition(&camera);
                context->MatrixMode(MATERIAL_VIEW);context->PushMatrix();context->LoadIdentity();
                context->MatrixMode(MATERIAL_PROJECTION);context->PushMatrix();context->LoadIdentity();
                context->Ortho(-100,-100,100,100,-100,100);
            }
            else context->GetWorldSpaceCameraPosition(&camera);
            const Vector delta=position-camera;
            const float distance=std::sqrt((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
            amount*=VisibilityUnitRange(distance,inputs.m_flDistanceInputMin,inputs.m_flDistanceInputMax);
        }
    }
    visibility->m_flAlphaVisibility=(inputs.m_flAlphaScaleMax-inputs.m_flAlphaScaleMin)*amount+inputs.m_flAlphaScaleMin;
    visibility->m_flRadiusVisibility=(inputs.m_flRadiusScaleMax-inputs.m_flRadiusScaleMin)*amount+inputs.m_flRadiusScaleMin;
    if(inputs.m_flRadiusScaleFOVBase!=0.0f)
    {
        VMatrix projection;context->GetMatrix(MATERIAL_PROJECTION,&projection);
        const float halfAngle=(inputs.m_flRadiusScaleFOVBase*0.5f)*0.01745329052209854f;
        visibility->m_flRadiusVisibility*= (1.0f/std::tan(halfAngle))/projection[0][0];
    }
}

bool GenerateParticleTrailQuad(const ParticleTrailGeometrySettings &settings,
    const Vector &position,const Vector &previous,const Vector &camera,
    float age,float inverseDeltaTime,float trailScale,float radius,Vector (&corners)[4])
{
    const float fade=age<settings.fadeInTime?age/settings.fadeInTime:1.0f;
    const Vector delta=previous-position;
    const float distance=std::sqrt((delta.y*delta.y+delta.x*delta.x)+delta.z*delta.z);
    const float inverseDistance=1.0f/distance;
    float length=((fade*distance)*inverseDeltaTime)*trailScale;
    if(!(length>0))return false;
    const float upper=length<=settings.maxLength?length:settings.maxLength;
    if(upper<settings.minLength)length=settings.minLength;
    else if(settings.maxLength<length)length=settings.maxLength;
    const Vector tail((length*inverseDistance)*delta.x,
        (length*inverseDistance)*delta.y,(length*delta.z)*inverseDistance);
    if(length<radius && settings.constrainRadius)radius=length;
    const Vector view=position-camera;
    const Vector side(view.y*tail.z-view.z*tail.y,
        view.z*tail.x-view.x*tail.z,view.x*tail.y-view.y*tail.x);
    const float inverseSide=1.0f/std::sqrt((side.y*side.y+side.x*side.x)+side.z*side.z);
    const float positive=radius*.5f,negative=radius*-.5f;
    corners[0].Init((positive*side.x)*inverseSide+position.x,
        (positive*side.y)*inverseSide+position.y,(positive*side.z)*inverseSide+position.z);
    corners[1].Init((negative*side.x)*inverseSide+position.x,
        (negative*side.y)*inverseSide+position.y,(negative*side.z)*inverseSide+position.z);
    corners[2]=corners[1]+tail;corners[3]=corners[0]+tail;
    return true;
}

bool AppendParticleTrailQuad(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t &record,
    const Vector &camera,float inverseDeltaTime,const Vector4D &textureRect,
    CMeshBuilder &builder,int vertexOffset)
{
    if(!record.m_nAlpha)return false;
    const int index=record.m_nIndex;
    const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,index);
    const float *previous=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,index);
    const float age=particles->m_flCurTime-*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,index);
    const float scale=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TRAIL_LENGTH,index);
    Vector corners[4];
    if(!GenerateParticleTrailQuad(settings,Vector(p[0],p[4],p[8]),
        Vector(previous[0],previous[4],previous[8]),camera,age,inverseDeltaTime,scale,record.m_flRadius,corners))return false;
    const float *color=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,index);
    const unsigned char red=static_cast<unsigned char>(RenderFloatBits(color[0]*255.0f+8388608.0f));
    const unsigned char green=static_cast<unsigned char>(RenderFloatBits(color[4]*255.0f+8388608.0f));
    const unsigned char blue=static_cast<unsigned char>(RenderFloatBits(color[8]*255.0f+8388608.0f));
    for(int i=0;i<4;++i)
    {
        builder.Position3fv(corners[i].Base());builder.Color4ub(red,green,blue,record.m_nAlpha);
        builder.TexCoord2f(0,(i==0||i==3)?textureRect.x:textureRect.z,i<2?textureRect.w:textureRect.y);
        builder.AdvanceVertex();
    }
    const int indices[]={0,1,2,0,2,3};
    for(int index:indices)builder.FastIndex(vertexOffset+index);
    return true;
}

static bool SampleTrailTexture(CParticleCollection *particles,int index,float animationRate,CSheet *sheet,Vector4D &rectangle)
{
    rectangle.Init(0,0,1,1);
    if(sheet)
    {
        const float sequence=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_SEQUENCE_NUMBER,index);
        if(!std::isfinite(sequence) || double(sequence)<-2147483648.0 || double(sequence)>=2147483648.0)return false;
        const float age=particles->m_flCurTime-*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,index);
        const SheetSequenceSample_t *sample=GetParticleSheetSample(sheet,age,animationRate*512.0f,static_cast<int>(sequence));
        if(!sample)return false;
        const auto &uv=sample->m_TextureCoordData[0];
        rectangle.Init(uv.m_fLeft_U0,uv.m_fTop_V0,uv.m_fRight_U0,uv.m_fBottom_V0);
    }
    return true;
}

bool AppendAnimatedParticleTrailQuad(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t &record,const Vector &camera,
    float animationRate,bool ignoreDeltaTime,CSheet *sheet,CMeshBuilder &builder,int vertexOffset)
{
    if(!record.m_nAlpha)return false;
    Vector4D rectangle;
    if(!SampleTrailTexture(particles,record.m_nIndex,animationRate,sheet,rectangle))return false;
    const float inverseDT=ignoreDeltaTime || particles->m_flDt==0?1.0f:1.0f/particles->m_flDt;
    return AppendParticleTrailQuad(settings,particles,record,camera,inverseDT,rectangle,builder,vertexOffset);
}

bool GenerateParticleTrailCard(const ParticleTrailGeometrySettings &settings,
    const Vector &position,const Vector &previous,float age,float inverseDeltaTime,
    float trailScale,float radius,const Vector &color,uint8 alpha,
    const Vector4D &tailColorScale,const Vector4D &textureRect,FastRopeVertex_t (&vertices)[4])
{
    if(!alpha)return false;
    const float ratio=age/settings.fadeInTime;
    const float fade=ratio<=1.0f?ratio:1.0f;
    const Vector delta=previous-position;
    const float squared=(delta.y*delta.y+delta.x*delta.x)+delta.z*delta.z;
    const float inverse=squared!=0?SubFloat(ReciprocalSqrtEstSIMD(ReplicateX4(squared)),0):0;
    float length=(((inverse*squared)*fade)*inverseDeltaTime)*trailScale;
    if(!(length>0))return false;
    const float upper=settings.maxLength<length?settings.maxLength:length;
    if(upper<settings.minLength)length=settings.minLength;
    else if(settings.maxLength<length)length=settings.maxLength;
    const Vector tail((length*delta.x)*inverse,(length*delta.y)*inverse,(length*delta.z)*inverse);
    if(settings.constrainRadius && length<=radius)radius=length;
    const Vector points[]={position-tail,position,position+tail,tail*2.0f+position};
    const uint32 packed=(RenderFloatBits(color.z*255.0f+8388608.0f)&255u)|
        ((RenderFloatBits(color.y*255.0f+8388608.0f)&255u)<<8)|
        ((RenderFloatBits(color.x*255.0f+8388608.0f)&255u)<<16)|(uint32(alpha)<<24);
    const Vector4D tailColor(color.x*tailColorScale.x,color.y*tailColorScale.y,
        color.z*tailColorScale.z,tailColorScale.w*(float(alpha)*(1.0f/255.0f)));
    for(int i=0;i<4;++i)
    {
        auto &v=vertices[i];v.m_vPosition.Init(i>=2?1.0f:0.0f,i<2?1.0f:0.0f,(i==1||i==2)?1.0f:0.0f);
        std::memcpy(&v.m_vColor,&packed,4);
        v.m_vP0.Init(points[0].x,points[0].y,points[0].z,radius);
        v.m_vP1.Init(points[1].x,points[1].y,points[1].z,radius);
        v.m_vP2.Init(points[2].x,points[2].y,points[2].z,radius);
        v.m_vP3.Init(points[3].x,points[3].y,points[3].z,radius);
        v.m_vCorners=textureRect;v.m_vEndPointColor=tailColor;
    }
    return true;
}

bool AppendAnimatedParticleTrailCard(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t &record,float animationRate,
    bool ignoreDeltaTime,CSheet *sheet,const Vector4D &tailColorScale,CMeshBuilder &builder,int vertexOffset)
{
    if(!record.m_nAlpha)return false;
    const int index=record.m_nIndex;
    Vector4D rectangle;if(!SampleTrailTexture(particles,index,animationRate,sheet,rectangle))return false;
    const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,index);
    const float *previous=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_PREV_XYZ,index);
    const float *color=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,index);
    const float age=particles->m_flCurTime-*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,index);
    const float scale=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TRAIL_LENGTH,index);
    const float inverseDT=ignoreDeltaTime || particles->m_flDt==0?1.0f:1.0f/particles->m_flDt;
    FastRopeVertex_t vertices[4];
    if(!GenerateParticleTrailCard(settings,Vector(p[0],p[4],p[8]),Vector(previous[0],previous[4],previous[8]),
        age,inverseDT,scale,record.m_flRadius,Vector(color[0],color[4],color[8]),record.m_nAlpha,tailColorScale,rectangle,vertices))return false;
    // Attribute writers support both the packed fast stream and arbitrary
    // material layouts without assuming that six texture channels are adjacent.
    for(const auto &v:vertices)
    {
        const uint32 packed=uint32(v.m_vColor);
        builder.Position3fv(v.m_vPosition.Base());
        builder.Color4ub((packed>>16)&255,(packed>>8)&255,packed&255,packed>>24);
        builder.TexCoord4fv(0,v.m_vP0.Base());builder.TexCoord4fv(1,v.m_vP1.Base());
        builder.TexCoord4fv(2,v.m_vP2.Base());builder.TexCoord4fv(3,v.m_vP3.Base());
        builder.TexCoord4fv(4,v.m_vCorners.Base());builder.TexCoord4fv(5,v.m_vEndPointColor.Base());
        builder.AdvanceVertex();
    }
    const int indices[]={0,1,2,0,2,3};for(int index:indices)builder.FastIndex(vertexOffset+index);
    return true;
}

bool DrawParticleTrailBatches(const ParticleTrailGeometrySettings &settings,
    CParticleCollection *particles,const ParticleRenderData_t *end,int count,
    float animationRate,bool ignoreDeltaTime,CSheet *sheet,const Vector4D &tailColorScale,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,CCachedParticleBatches *cache)
{
    if(count<=0)return true;
    context->Bind(material,nullptr);
    const bool card=material->IsSpriteCard();
    Vector camera;context->GetWorldSpaceCameraPosition(&camera);
    const int vertices=context->GetMaxVerticesToRender(material);
    const int indices=context->GetMaxIndicesToRender();
    const int capacity=MIN(16384,MIN(vertices/4,indices/6));
    if(capacity<1)return false;
    if(!card)cache=nullptr;
    if(cache && cache->GetCachedRenderListCount()!=count)
    {cache->ClearBatches();cache->SetCachedRenderListCount(count);}
    int batchIndex=0;
    while(count>0)
    {
        const int batch=MIN(count,capacity);
        IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
        ICachedPerFrameMeshData *cached=cache?cache->GetCachedBatch(batchIndex):nullptr;
        if(cached)
        {
            mesh->ReconstructFromCachedPerFrameMeshData(cached);
            mesh->DrawModulated(modulation);
            // Invisible trails do not have mesh indices, but still occupy
            // render-list records. Advance by records, not cached index count.
            end-=batch;count-=batch;++batchIndex;continue;
        }
        CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,batch*4,batch*6);
        int emitted=0;
        for(int i=0;i<batch;++i)
        {
            const ParticleRenderData_t &record=*--end;
            const bool written=card?
                AppendAnimatedParticleTrailCard(settings,particles,record,animationRate,ignoreDeltaTime,sheet,tailColorScale,builder,emitted*4):
                AppendAnimatedParticleTrailQuad(settings,particles,record,camera,animationRate,ignoreDeltaTime,sheet,builder,emitted*4);
            if(written)++emitted;
        }
        builder.End();
        if(cache && batchIndex<MAX_CACHED_PARTICLE_BATCHES)
            cache->SetCachedBatch(batchIndex,mesh->GetCachedPerFrameMeshData());
        mesh->DrawModulated(modulation);count-=batch;++batchIndex;
    }
    return true;
}

bool ShouldCullParticleSystem(const CullSystemByControlPointData_t &data,
    CParticleCollection *particles,IMatRenderContext *context,int viewDepth)
{
    if(particles->m_pDef->IsScreenSpaceEffect())return false;
    if(data.m_nCullControlPoint==-1 || data.m_nViewRecursionDepthStart==-1 ||
        viewDepth<data.m_nViewRecursionDepthStart)return false;
    Vector camera;context->GetWorldSpaceCameraPosition(&camera);
    const CParticleControlPoint &point=particles->ControlPoint(data.m_nCullControlPoint);
    Vector direction=camera-point.m_Position;
    const float length=std::sqrt((direction.x*direction.x+direction.y*direction.y)+direction.z*direction.z);
    direction*=1.0f/(length+1.1920928955078125e-7f);
    const Vector &up=point.m_UpVector;
    const float dot=(direction.y*up.y+direction.x*up.x)+direction.z*up.z;
    return dot< -0.1f;
}

int ParticleQuadBatchSize(int active,int first,int maxVertices,int maxIndices,int *vertices,int *indices)
{
    const int count=MIN(active-first,MIN(maxVertices/4,maxIndices/6));
    *vertices=count*4;*indices=count*6;return count;
}
int ParticleRopeBatchSize(int active,int first,int subdivisions,int maxVertices,int maxIndices,int *vertices,int *indices)
{
    if(first>=active-1 || active<=1){*vertices=0;*indices=0;return 0;}
    int capacity=MIN((maxVertices-2)/(subdivisions*2)+1,maxIndices/(subdivisions*6));
    const int remaining=active-first;
    // Preserve the native rule that avoids leaving a single trailing particle.
    if(capacity==remaining-1)--capacity;
    const int count=MIN(remaining,capacity);
    *vertices=(count-1)*subdivisions*2+2;
    *indices=count*subdivisions*6;
    return count;
}

int ParticleRopeCardBatchCapacity(int active,int subdivisions,int maxVertices,int maxIndices)
{
    if(active<2 || maxVertices<2)return 0;
    return MIN(active-1,MIN((maxVertices-2)/(2*subdivisions),maxIndices/(6*subdivisions)));
}
