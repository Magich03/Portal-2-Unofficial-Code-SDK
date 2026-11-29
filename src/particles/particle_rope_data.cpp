#include <cmath>
#include <cfloat>
#include <vector>
#include "particle_rope_data.h"
#include "particle_render_data.h"
#include <cstring>

void RopeRenderInfo_t::Init(CParticleCollection *particles)
{
    m_pParticles=particles;
    m_pXYZ=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_XYZ,&m_nXYZStride);
    m_pRadius=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_RADIUS,&m_nRadStride);
    m_pRGB=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,&m_nRGBStride);
    m_pAlpha=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_ALPHA,&m_nAlphaStride);
    m_pAlpha2=particles->GetM128AttributePtr(PARTICLE_ATTRIBUTE_ALPHA2,&m_nAlpha2Stride);
}
static unsigned char RopeColorByte(float value)
{
    const float packed=value*255.0f+8388608.0f;
    unsigned int bits;std::memcpy(&bits,&packed,sizeof(bits));return static_cast<unsigned char>(bits);
}
void RopeRenderInfo_t::GenerateSeg(int index,BeamSeg_t *segment)
{
    const int block=index/4,lane=index&3;
    const float *position=reinterpret_cast<const float *>(m_pXYZ+block*m_nXYZStride)+lane;
    const float *color=reinterpret_cast<const float *>(m_pRGB+block*m_nRGBStride)+lane;
    const float *radius=reinterpret_cast<const float *>(m_pRadius+block*m_nRadStride)+lane;
    const float *alpha=reinterpret_cast<const float *>(m_pAlpha+block*m_nAlphaStride)+lane;
    const float *alpha2=reinterpret_cast<const float *>(m_pAlpha2+block*m_nAlpha2Stride)+lane;
    segment->m_vPos.x=position[0];segment->m_vPos.y=position[4];segment->m_vPos.z=position[8];
    segment->m_color.r=RopeColorByte(color[0]);segment->m_color.g=RopeColorByte(color[4]);
    segment->m_color.b=RopeColorByte(color[8]);segment->m_color.a=RopeColorByte((*alpha2)*(*alpha));
    segment->m_flWidth=*radius;
    // Position padding and texture coordinate are intentionally left untouched.
}

int GenerateRopeSegments(RopeRenderInfo_t &info,int first,int count,int subdivisions,
    float textureOffset,float textureScale,float &distance,BeamSeg_t *output)
{
    if(first==0)distance=0;
    const auto position=[&](int index)
    {
        const float *p=reinterpret_cast<const float *>(info.m_pXYZ+(index/4)*info.m_nXYZStride)+(index&3);
        return Vector(p[0],p[4],p[8]);
    };
    BeamSeg_t previous;info.GenerateSeg(first,&previous);
    previous.m_flTexCoord=(distance+textureOffset)*textureScale;
    int written=0;output[written++]=previous;
    const float inverse=1.0f/float(subdivisions);
    for(int segment=1;segment<count;++segment)
    {
        const int index=first+segment;
        BeamSeg_t next;info.GenerateSeg(index,&next);
        const Vector delta=next.m_vPos-previous.m_vPos;
        distance+=std::sqrt((delta.z*delta.z+delta.x*delta.x)+delta.y*delta.y);
        next.m_flTexCoord=(distance+textureOffset)*textureScale;
        if(subdivisions>1)
        {
            const Vector p0=position(MAX(0,index-2)),p1=previous.m_vPos,p2=next.m_vPos;
            const Vector p3=position(MIN(index+1,info.m_pParticles->m_nActiveParticles-1));
            const unsigned char from[]={previous.m_color.r,previous.m_color.g,previous.m_color.b,previous.m_color.a};
            const unsigned char to[]={next.m_color.r,next.m_color.g,next.m_color.b,next.m_color.a};
            float color[4],increment[4];
            for(int channel=0;channel<4;++channel)
            {
                color[channel]=float(from[channel])*(1.0f/255.0f);
                increment[channel]=(float(to[channel])*(1.0f/255.0f)-color[channel])*inverse;
            }
            const float textureStep=(next.m_flTexCoord-previous.m_flTexCoord)*inverse;
            const float widthStep=(next.m_flWidth-previous.m_flWidth)*inverse;
            BeamSeg_t intermediate=previous;
            for(int part=1;part<subdivisions;++part)
            {
                for(int channel=0;channel<4;++channel)color[channel]+=increment[channel];
                intermediate.m_color.r=RopeColorByte(color[0]);intermediate.m_color.g=RopeColorByte(color[1]);
                intermediate.m_color.b=RopeColorByte(color[2]);intermediate.m_color.a=RopeColorByte(color[3]);
                intermediate.m_flTexCoord+=textureStep;intermediate.m_flWidth+=widthStep;
                Catmull_Rom_Spline(p0,p1,p2,p3,float(part)/float(subdivisions),intermediate.m_vPos);
                output[written++]=intermediate;
            }
        }
        output[written++]=next;previous=next;
    }
    return written;
}

void RenderRopeMesh(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,CMeshBuilder &builder,
    int vertexOffset,int first,int count,float &distance)
{
    if(material->IsSpriteCard())return;
    float scale=settings.textureScale,offset=settings.textureOffset;
    if(RopeUsesControlPointScaling(settings))
    {
        const Vector delta=particles->GetControlPointAtCurrentTime(settings.scaleCP1)
            -particles->GetControlPointAtCurrentTime(settings.scaleCP2);
        const float length=std::sqrt((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
        if(settings.scaleByDistance)scale=1.0f/(settings.texelSize*length+FLT_EPSILON);
        // Native RenderUnsorted scales the offset here, despite the setting name.
        if(settings.scaleScrollByDistance)offset=(length/float(material->GetMappingWidth()))*offset;
        if(settings.scaleOffsetByDistance)offset+=(length/float(material->GetMappingWidth()))*settings.textureOffset;
    }
    offset+=particles->m_flCurTime*settings.scrollRate;
    RopeRenderInfo_t info;info.Init(particles);
    std::vector<BeamSeg_t> segments((count-1)*settings.subdivisions+1);
    GenerateRopeSegments(info,first,count,settings.subdivisions,offset,scale,distance,segments.data());
    CBeamSegDraw beam;beam.Start(context,int(segments.size()),material,&builder,vertexOffset);
    for(auto &segment:segments)beam.NextSeg(&segment);
    beam.End();
}

namespace
{
template<class Vertex>
void WriteRopeCardFields(Vertex &out,const RopeCardSpan &span,float t,float textureV,float side)
{
    out.m_vPosition.Init(t,textureV,side);
    out.m_vColor=span.packedColor;
    out.m_vP0=span.control[0];out.m_vP1=span.control[1];
    out.m_vP2=span.control[2];out.m_vP3=span.control[3];
    out.m_vCorners.Init(0,0,1,1);
    out.m_vEndPointColor=span.endpointColor;
}
template<class Vertex>
void WriteOrientedRopeCardPair(Vertex *out,const RopeCardSpan &span,float t,float textureV)
{
    for(int side=0;side<2;++side)
    {
        WriteRopeCardFields(out[side],span,t,textureV,float(side));
        out[side].m_vNormal0=span.normal[0];out[side].m_vNormal1=span.normal[1];
        // The 144-byte stream's final eight bytes are not written by native code.
    }
}
}
void WriteRopeCardPair(FastRopeVertex_t *out,const RopeCardSpan &span,float t,float textureV)
{
    WriteRopeCardFields(out[0],span,t,textureV,0);
    WriteRopeCardFields(out[1],span,t,textureV,1);
}
void WriteRopeCardPair(FastRopeVertexNormal_t *out,const RopeCardSpan &span,float t,float textureV)
{ WriteOrientedRopeCardPair(out,span,t,textureV); }
void WriteRopeCardPair(FastRopeVertexNormalCacheAligned_t *out,const RopeCardSpan &span,float t,float textureV)
{ WriteOrientedRopeCardPair(out,span,t,textureV); }

void SampleRopeCardSpan(CParticleCollection *particles,int first,bool oriented,RopeCardSpan &span)
{
    const auto point=[&](int index)
    {
        const float *p=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_XYZ,index);
        return Vector4D(p[0],p[4],p[8],*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_RADIUS,index));
    };
    span.control[1]=point(first);span.control[2]=point(first+1);
    if(first)span.control[0]=point(first-1);
    else for(int axis=0;axis<4;++axis)span.control[0][axis]=span.control[1][axis]-(span.control[2][axis]-span.control[1][axis]);
    if(first+2<particles->m_nActiveParticles)span.control[3]=point(first+2);
    else for(int axis=0;axis<4;++axis)
        span.control[3][axis]=particles->m_nActiveParticles==2
            ?(span.control[2][axis]-span.control[1][axis])+span.control[2][axis]
            :span.control[2][axis]*2.0f-span.control[1][axis];
    const float *color=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,first);
    const float alpha=*particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA2,first)
        * *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,first);
    const unsigned int packed=unsigned(RopeColorByte(color[8]))
        |(unsigned(RopeColorByte(color[4]))<<8)|(unsigned(RopeColorByte(color[0]))<<16)
        |(unsigned(RopeColorByte(alpha))<<24);
    std::memcpy(&span.packedColor,&packed,sizeof(packed));
    color=particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_TINT_RGB,first+1);
    span.endpointColor.Init(color[0],color[4],color[8],
        *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA2,first+1)
        * *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_ALPHA,first+1));
    if(oriented)for(int side=0;side<2;++side)
    {
        const float *normal=particles->GetFloatAttributePtr(21,first+side);
        span.normal[side].Init(normal[0],normal[4],normal[8]);
    }
}

RopeCardTextureState InitializeRopeCardTexture(const RopeMeshSettings &settings,
    CParticleCollection *particles,float materialMappingWidth)
{
    const float inverseWidth=1.0f/materialMappingWidth;
    float offset=inverseWidth*settings.textureOffset;
    float distanceScale=settings.texelSize,scroll=settings.scrollRate;
    if(RopeUsesControlPointScaling(settings))
    {
        const Vector delta=particles->GetControlPointAtCurrentTime(settings.scaleCP1)
            -particles->GetControlPointAtCurrentTime(settings.scaleCP2);
        const float distance=std::sqrt((delta.y*delta.y+delta.z*delta.z)+delta.x*delta.x);
        if(settings.scaleByDistance)distanceScale=1.0f/(settings.texelSize*distance+FLT_EPSILON);
        if(settings.scaleScrollByDistance)scroll=((inverseWidth*distance)*distanceScale)*scroll;
        if(settings.scaleOffsetByDistance)offset=(inverseWidth*distance+1.0f)*offset;
    }
    RopeCardTextureState state;
    state.textureV=(particles->m_flCurTime*scroll+offset)+settings.textureOffset;
    const float tStep=float(1.0/double(settings.subdivisions));
    state.stepPerWorldUnit=tStep*distanceScale;
    return state;
}
float RopeCardTextureStep(const RopeCardTextureState &texture,const RopeCardSpan &span)
{
    const float x=span.control[2].x-span.control[1].x;
    const float y=span.control[2].y-span.control[1].y;
    const float z=span.control[2].z-span.control[1].z;
    return std::sqrt((y*y+z*z)+x*x)*texture.stepPerWorldUnit;
}

template<class Vertex>
int GenerateRopeCardStream(const RopeMeshSettings &settings,CParticleCollection *particles,
    float mappingWidth,Vertex *vertices,unsigned short *indices)
{
    if(particles->m_nActiveParticles<2)return 0;
    RopeCardTextureState texture=InitializeRopeCardTexture(settings,particles,mappingWidth);
    const float tStep=float(1.0/double(settings.subdivisions));
    RopeCardSpan span;
    int vertexCount=0;
    for(int first=0;first<particles->m_nActiveParticles-1;++first)
    {
        SampleRopeCardSpan(particles,first,sizeof(Vertex)!=sizeof(FastRopeVertex_t),span);
        const float textureStep=RopeCardTextureStep(texture,span);
        float t=0;
        for(int part=0;part<settings.subdivisions;++part)
        {
            WriteRopeCardPair(vertices+vertexCount,span,t,texture.textureV);
            vertexCount+=2;t+=tStep;texture.textureV+=textureStep;
        }
    }
    WriteRopeCardPair(vertices+vertexCount,span,1,texture.textureV);vertexCount+=2;
    for(int base=0;base<vertexCount-2;base+=2)
    {
        *indices++=static_cast<unsigned short>(base);
        *indices++=static_cast<unsigned short>(base+1);
        *indices++=static_cast<unsigned short>(base+2);
        *indices++=static_cast<unsigned short>(base+1);
        *indices++=static_cast<unsigned short>(base+3);
        *indices++=static_cast<unsigned short>(base+2);
    }
    return vertexCount;
}
template int GenerateRopeCardStream<FastRopeVertex_t>(const RopeMeshSettings &,CParticleCollection *,float,FastRopeVertex_t *,unsigned short *);
template int GenerateRopeCardStream<FastRopeVertexNormal_t>(const RopeMeshSettings &,CParticleCollection *,float,FastRopeVertexNormal_t *,unsigned short *);
template int GenerateRopeCardStream<FastRopeVertexNormalCacheAligned_t>(const RopeMeshSettings &,CParticleCollection *,float,FastRopeVertexNormalCacheAligned_t *,unsigned short *);

bool DrawRopeCardSingleBatch(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,CCachedParticleBatches *cache)
{
    const int intervals=particles->m_nActiveParticles-1;
    if(intervals<1)return true;
    context->Bind(material,nullptr);
    const int maxVertices=context->GetMaxVerticesToRender(material);
    const int maxIndices=context->GetMaxIndicesToRender();
    const int capacity=ParticleRopeCardBatchCapacity(particles->m_nActiveParticles,settings.subdivisions,maxVertices,maxIndices);
    if(capacity<intervals)return false;
    const int vertexCount=2*(intervals*settings.subdivisions+1);
    const int indexCount=6*intervals*settings.subdivisions;
    IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
    if(cache && cache->GetCachedBatch(0))
    {
        mesh->ReconstructFromCachedPerFrameMeshData(cache->GetCachedBatch(0));
        mesh->DrawModulated(modulation);return true;
    }
    CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,vertexCount,indexCount);
    const int stride=builder.VertexSize();void *vertices=builder.BaseVertexData();
    if(stride!=112 && stride!=136 && stride!=144){builder.End();return false;}
    const float width=float(material->GetMappingWidth());
    std::vector<unsigned short> indices(indexCount);
    switch(stride)
    {
    case 112:GenerateRopeCardStream(settings,particles,width,static_cast<FastRopeVertex_t *>(vertices),indices.data());break;
    case 136:GenerateRopeCardStream(settings,particles,width,static_cast<FastRopeVertexNormal_t *>(vertices),indices.data());break;
    case 144:GenerateRopeCardStream(settings,particles,width,static_cast<FastRopeVertexNormalCacheAligned_t *>(vertices),indices.data());break;
    }
    builder.FastAdvanceNVertices(vertexCount);
    for(unsigned short index:indices)builder.FastIndex(index);
    builder.End();
    if(cache)cache->SetCachedBatch(0,mesh->GetCachedPerFrameMeshData());
    mesh->DrawModulated(modulation);
    return true;
}

bool DrawRopeCardBatches(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,CCachedParticleBatches *cache)
{
    if(particles->m_nActiveParticles<2)return true;
    if(settings.subdivisions<1)return false;
    const int64 totalQuads=int64(particles->m_nActiveParticles-1)*settings.subdivisions;
    context->Bind(material,nullptr);
    const int maxVertices=context->GetMaxVerticesToRender(material);
    const int maxIndices=context->GetMaxIndicesToRender();
    if(maxVertices<4 || maxIndices<6)return false;
    // Each mesh uses 16-bit indices and retains one endpoint pair.
    const int capacity=MIN(32767,MIN((maxVertices-2)/2,maxIndices/6));
    const int64 batchCount=(totalQuads+capacity-1)/capacity;
    if(cache)
    {
        bool complete=batchCount<=MAX_CACHED_PARTICLE_BATCHES;
        for(int i=0;i<MAX_CACHED_PARTICLE_BATCHES;++i)
            if(bool(cache->GetCachedBatch(i))!=(i<batchCount))complete=false;
        if(complete)
        {
            for(int i=0;i<batchCount;++i)
            {
                IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
                mesh->ReconstructFromCachedPerFrameMeshData(cache->GetCachedBatch(i));
                mesh->DrawModulated(modulation);
            }
            return true;
        }
        // Never combine a cached prefix with a regenerated suffix. The spline
        // and accumulated texture state must describe a single complete stream.
        cache->ClearBatches();
        if(batchCount>MAX_CACHED_PARTICLE_BATCHES)cache=nullptr;
    }
    RopeCardTextureState texture=InitializeRopeCardTexture(settings,particles,float(material->GetMappingWidth()));
    const float tStep=float(1.0/double(settings.subdivisions));
    float t=0;
    int64 first=0;int batch=0;
    while(first<totalQuads)
    {
        const int quads=int(MIN(int64(capacity),totalQuads-first));
        const int vertexCount=2*(quads+1);
        IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
        CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,vertexCount,quads*6);
        const int stride=builder.VertexSize();
        if(stride!=112 && stride!=136 && stride!=144)
        {builder.End();if(cache)cache->ClearBatches();return false;}
        unsigned char *vertices=static_cast<unsigned char *>(builder.BaseVertexData());
        for(int pair=0;pair<=quads;++pair)
        {
            const int64 global=first+pair;
            const bool last=global==totalQuads;
            const int spanIndex=last?particles->m_nActiveParticles-2:int(global/settings.subdivisions);
            if(last)t=1;
            else if(global%settings.subdivisions==0)t=0;
            RopeCardSpan span;SampleRopeCardSpan(particles,spanIndex,stride!=112,span);
            void *output=vertices+2*pair*stride;
            switch(stride)
            {
            case 112:WriteRopeCardPair(static_cast<FastRopeVertex_t *>(output),span,t,texture.textureV);break;
            case 136:WriteRopeCardPair(static_cast<FastRopeVertexNormal_t *>(output),span,t,texture.textureV);break;
            case 144:WriteRopeCardPair(static_cast<FastRopeVertexNormalCacheAligned_t *>(output),span,t,texture.textureV);break;
            }
            // Retain endpoint state for the next mesh's repeated first pair.
            if(pair<quads){texture.textureV+=RopeCardTextureStep(texture,span);t+=tStep;}
        }
        builder.FastAdvanceNVertices(vertexCount);
        for(int quad=0;quad<quads;++quad)
        {
            const int base=quad*2;
            builder.FastIndex(base);builder.FastIndex(base+1);builder.FastIndex(base+2);
            builder.FastIndex(base+1);builder.FastIndex(base+3);builder.FastIndex(base+2);
        }
        builder.End();
        if(cache)cache->SetCachedBatch(batch,mesh->GetCachedPerFrameMeshData());
        mesh->DrawModulated(modulation);first+=quads;++batch;
    }
    return true;
}

float NormalizeRopeSettings(RopeMeshSettings &settings)
{
    if(settings.subdivisions<=0)settings.subdivisions=1;
    if(settings.texelSize<=0)settings.texelSize=1;
    return float(1.0/double(settings.subdivisions));
}
float InitializeRopeContext(const RopeMeshSettings &settings,IMaterial *material,float *context)
{
    context[0]=0;
    for(int i=0;i<settings.subdivisions;++i)context[i+1]=float(i)/float(settings.subdivisions);
    return material?1.0f/(float(material->GetMappingWidth())*settings.texelSize):1.0f;
}

bool RopeUsesControlPointScaling(const RopeMeshSettings &settings)
{
    return (settings.scaleByDistance||settings.scaleScrollByDistance||settings.scaleOffsetByDistance)
        && settings.scaleCP1>=0 && settings.scaleCP2>=0;
}
uint64 RopeReadControlPointMask(const RopeMeshSettings &settings)
{
    if(!RopeUsesControlPointScaling(settings))return 0;
    const auto mask=[](int index)->uint64
    {
        const unsigned shift=unsigned(index)&255u;
        return shift<64?(uint64(1)<<shift):0;
    };
    return mask(settings.scaleCP1)|mask(settings.scaleCP2);
}

bool DrawRopeMesh(const RopeMeshSettings &settings,CParticleCollection *particles,
    IMaterial *material,IMatRenderContext *context,const Vector4D &modulation,float &distance)
{
    if(material->IsSpriteCard())return false;
    context->Bind(material,nullptr);
    const int maxVertices=context->GetMaxVerticesToRender(material);
    const int maxIndices=context->GetMaxIndicesToRender();
    int first=0;
    while(first<particles->m_nActiveParticles)
    {
        int vertices,indices;
        const int count=ParticleRopeBatchSize(particles->m_nActiveParticles,first,
            settings.subdivisions,maxVertices,maxIndices,&vertices,&indices);
        if(count<2)return count==0 && first>=particles->m_nActiveParticles-1;
        IMesh *mesh=context->GetDynamicMesh(true,nullptr,nullptr,nullptr);
        CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,vertices,indices);
        RenderRopeMesh(settings,particles,material,context,builder,0,first,count,distance);
        builder.End();mesh->DrawModulated(modulation);
        first+=count;
    }
    return true;
}
