#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "materialsystem/imesh.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "tier1/KeyValues.h"
#include "tier2/renderutils.h"
#include "tier2/beamsegdraw.h"
#include "particle_material_system_test_interface.h"
#include "sheet_material_test_interfaces.h"
#include "render_context_test_interface.h"
#include "wireframe_mesh_test_interface.h"

extern IMaterialSystem *materials;
extern IMaterialSystem *g_pMaterialSystem;
extern void InitializeStandardMaterials();
extern void ShutdownStandardMaterials();

#include "renderutils_draw_fixture.h"

class BeamContext final : public TestRenderContext {
public:
    WireframeTestMesh mesh; int cameraCalls=0, meshCalls=0;
    void GetWorldSpaceCameraPosition(Vector *p) override { p->Init(0,0,10); ++cameraCalls; }
    IMesh *GetDynamicMesh(bool buffered, IMesh *v, IMesh *i, IMaterial *m) override {
        if(!buffered || v || i || m)std::abort(); ++meshCalls; return &mesh;
    }
};
static void TestBeamMeshes() {
    const int counts[]={2,3,8};
    for(int supplied=0;supplied<2;++supplied)for(int count: counts) {
        BeamContext context; auto &mesh=context.mesh;
        mesh.expectedVertices=count*2; mesh.expectedIndices=supplied?(count-1)*6:count*2;
        CMeshBuilder builder;
        if(supplied)builder.Begin(&mesh,MATERIAL_TRIANGLES,count*2,(count-1)*6);
        CBeamSegDraw beam; beam.Start(&context,count,nullptr,supplied?&builder:nullptr,0);
        for(int i=0;i<count;++i){
            BeamSeg_t segment={};segment.m_vPos.Init(float(i*3),0,0);
            segment.m_flWidth=float(i+2);segment.m_flTexCoord=float(i)*.25f;
            segment.m_color.r=20+i;segment.m_color.g=80;segment.m_color.b=140;segment.m_color.a=200;
            beam.NextSeg(&segment);
        }
        beam.End();if(supplied)builder.End();
        if(context.cameraCalls!=1 || context.meshCalls!=!supplied || mesh.draws!=!supplied || mesh.unlocks!=1)std::abort();
        for(int i=0;i<count;++i)for(int side=0;side<2;++side){
            const auto &v=mesh.vertices[2*i+side];
            if(std::fabs(v.position[0]-i*3)>0.002f || std::fabs(v.position[1]-(side?1:-1)*(i+2)*.5f)>0.002f || v.position[2]!=0)std::abort();
            if(v.color[0]!=140 || v.color[1]!=80 || v.color[2]!=20+i || v.color[3]!=200)std::abort();
            for(int stage=0;stage<2;++stage)if(v.uv[stage][0]!=side || v.uv[stage][1]!=i*.25f)std::abort();
            if(std::fabs(v.tangentS[1]+1)>0.002f || std::fabs(v.tangentT[1])>0.002f)std::abort();
            float len=0;for(float x:v.tangentT)len+=x*x;if(std::fabs(len-1)>0.002f)std::abort();
        }
        if(supplied){const int offsets[]={0,1,2,1,3,2};for(int i=0;i<count-1;++i)for(int j=0;j<6;++j)if(mesh.indices[i*6+j]!=i*2+offsets[j])std::abort();}
        else for(int i=0;i<count*2;++i)if(mesh.indices[i]!=i)std::abort();
    }
}

int main()
{
    TestBeamMeshes();
    MaterialService service;materials=g_pMaterialSystem=&service;
    ShutdownStandardMaterials();
    for(int cycle=0;cycle<3;++cycle)
    {
        InitializeStandardMaterials();InitializeStandardMaterials();
        if(service.calls!=(cycle+1)*4)return 1;
        for(auto &material:service.material)if(material.refs!=1)return 2;
        ShutdownStandardMaterials();ShutdownStandardMaterials();
        for(auto &material:service.material)if(material.refs!=0)return 3;
    }
    // Every box edge must appear twice (one for each adjoining face), regardless
    // of face traversal order. Check translated and quarter-turn rotated boxes.
    int draws=0;
    for(int rotated=0;rotated<2;++rotated)for(int depth=0;depth<2;++depth)
    {
        auto &ctx=service.context;
        RenderWireframeBox(Vector(10,20,30),QAngle(0,rotated?90:0,0),
            Vector(-2,-3,-4),Vector(5,7,9),Color(17,93,201,127),depth!=0);
        ++draws;
        if(ctx.bound!=&service.material[depth?0:1] || ctx.begins!=draws ||
            ctx.ends!=draws || ctx.releases!=draws || ctx.mesh.draws!=draws ||
            ctx.mesh.unlocks!=draws || ctx.mesh.primitive!=MATERIAL_LINES)return 4;
        int corners[48],edges[8][8]{};
        for(int v=0;v<48;++v)
        {
            auto &vert=ctx.mesh.vertices[v];
            if(vert.color[0]!=201 || vert.color[1]!=93 || vert.color[2]!=17 || vert.color[3]!=127)return 5;
            float x=vert.position[0]-10,y=vert.position[1]-20,z=vert.position[2]-30;
            if(rotated){float temp=x;x=y;y=-temp;}
            const float values[]={x,y,z},lo[]={-2,-3,-4},hi[]={5,7,9};
            int corner=0;
            for(int a=0;a<3;++a)
                if(std::fabs(values[a]-hi[a])<0.0001f)corner|=1<<a;
                else if(std::fabs(values[a]-lo[a])>=0.0001f)return 6;
            corners[v]=corner;
            if(ctx.mesh.indices[v]!=v)return 7;
        }
        for(int v=0;v<48;v+=2){int a=corners[v],b=corners[v+1];if(a>b){int t=a;a=b;b=t;}++edges[a][b];}
        for(int a=0;a<8;++a)for(int b=a;b<8;++b)
        {int d=a^b;bool edge=d==1 || d==2 || d==4;if(edges[a][b]!=(edge?2:0))return 8;}
    }
    ShutdownStandardMaterials();
    for(auto &material:service.material)if(material.refs!=0)return 9;
    materials=g_pMaterialSystem=nullptr;
    std::puts("Native utility material lifecycle and wireframe geometry, colors, indices and context calls passed");
    return 0;
}
