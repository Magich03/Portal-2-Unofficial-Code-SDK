#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "tier1/utlobjectreference.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "tier1/utlvector.h"
#define private public
#include "bitmap/psheet.h"
#undef private
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/imesh.h"
#include "sheet_material_test_interfaces.h"
#include "sheet_mesh_test_interface.h"

static int materialSystemPresence;
IMaterialSystem *materials = reinterpret_cast<IMaterialSystem *>(&materialSystemPresence);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"sheet draw line %d: %s\n",__LINE__,#x); return 1; } } while(0)

int main()
{
    TestIMaterial material;
    TestIMaterialVar dual;
    material.dual=&dual;
    const Vector center(10,20,30);
    const float corners[4][2]={{0,0},{1,0},{1,1},{0,1}};
    const unsigned short triangles[6]={0,1,2,0,2,3};
    for(int sprite=0;sprite<2;++sprite)for(int overrideCard=0;overrideCard<2;++overrideCard)
    for(int two=0;two<2;++two)for(int loaded=0;loaded<2;++loaded)
    {
        material.sprite=sprite!=0;dual.Integer(two);
        CSheetExtended sheet(&material);
        if(loaded)
        {
            sheet.m_pSheetData=new CSheet;
            auto &entries=sheet.m_pSheetData->m_SheetInfo;entries.SetCount(2);
            for(int seq=0;seq<2;++seq)
            {
                auto &entry=entries[seq];entry=CSheet::SheetInfo_t{};entry.m_nNumFrames=2;entry.m_flFrameSpan=1;
                entry.m_pSamples=new SheetSequenceSample_t[SEQUENCE_SAMPLE_COUNT]{};
                for(int i=0;i<SEQUENCE_SAMPLE_COUNT;++i)
                {
                    auto &sample=entry.m_pSamples[i];sample.m_fBlendFactor=float(i)/1024;
                    for(int image=0;image<2;++image)
                    {
                        const float offset=float(seq*100+i+image*10);
                        sample.m_TextureCoordData[image]={offset,offset+1,offset+2,offset+3,offset+4,offset+5,offset+6,offset+7};
                    }
                }
            }
        }
        TestMesh mesh;
        sheet.DrawSheet(&mesh,center,3,0,100,1,true,1,overrideCard!=0);
        CHECK(mesh.draws==1 && mesh.unlocks==1 && mesh.primitive==MATERIAL_TRIANGLES);
        CHECK(!memcmp(mesh.indices,triangles,sizeof(triangles)));
        for(int i=0;i<4;++i)
        {
            const auto &vertex=mesh.vertices[i];
            for(auto color:vertex.color)CHECK(color==255);
            if(sprite && !overrideCard)
            {
                CHECK(!memcmp(vertex.position,center.Base(),sizeof(vertex.position)));
                for(int c=0;c<4;++c)
                {
                    const float unit=c<2?0.0f:1.0f;
                    CHECK(vertex.uv[0][c]==(loaded?float(100+c):unit));
                    CHECK(vertex.uv[1][c]==(loaded?float(104+c):unit));
                    CHECK(vertex.uv[4][c]==(loaded?float(110+c):unit));
                    CHECK(vertex.uv[5][c]==(two?(loaded?float(110+c):unit):0));
                    CHECK(vertex.uv[6][c]==(two?(loaded?float(114+c):unit):0));
                }
                CHECK(vertex.uv[2][0]==(loaded?100.0f/1024:1));
                CHECK(vertex.uv[2][1]==0 && vertex.uv[2][2]==3 && vertex.uv[2][3]==0);
                CHECK(vertex.uv[3][0]==corners[i][0] && vertex.uv[3][1]==corners[i][1]);
                CHECK(vertex.uv[7][0]==(two?(loaded?10.0f/1024:1):0));
                for(int c=1;c<4;++c)CHECK(vertex.uv[7][c]==0);
            }
            else
            {
                CHECK(vertex.position[0]==10+(corners[i][0]?3:-3));
                CHECK(vertex.position[1]==20+(corners[i][1]?3:-3));
                CHECK(vertex.position[2]==30);
                CHECK(vertex.uv[0][0]==(loaded?100+2*corners[i][0]:corners[i][0]));
                CHECK(vertex.uv[0][1]==(loaded?101+2*corners[i][1]:corners[i][1]));
            }
        }
        if(loaded)
        {
            TestMesh untouched;
            sheet.DrawSheet(&untouched,center,1,99,0,1,false);
            CHECK(!untouched.draws && !untouched.unlocks);
        }
    }
    CHECK(material.refs==0);
    puts("PASS: 16 native sheet drawing combinations, geometry, indices and eight shader channels");
}
