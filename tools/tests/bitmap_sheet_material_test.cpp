#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "bitmap/psheet.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "tier1/utlbuffer.h"

#include "sheet_material_test_interfaces.h"

// CMaterialReference intentionally skips engine calls after the material
// system shuts down. This presence token models a live service; no method on
// it is used by pointer-based material initialization or release.
static int materialSystemPresence;
IMaterialSystem *materials = reinterpret_cast<IMaterialSystem *>(&materialSystemPresence);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"sheet material line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main()
{
    CHECK(!CSheetExtended::IsMaterialDualSequence(nullptr));
    CHECK(!CSheetExtended::IsMaterialSeparateAlphaColorMaterial(nullptr));
    { CSheetExtended empty(nullptr); CHECK(!empty.ValidSheetData()); }
    CUtlBuffer data;
    data.PutInt(0); data.PutInt(1);
    data.PutInt(0); data.PutInt(0); data.PutInt(1); data.PutFloat(2);
    data.PutFloat(2);
    data.PutFloat(0.125f); data.PutFloat(0.25f); data.PutFloat(0.75f); data.PutFloat(0.875f);
    TestIMaterial material;
    TestIMaterialVar base,dual,blend;
    TestITexture texture;
    material.dual=&dual; material.blend=&blend;
    for (int mode=0; mode<8; ++mode)
    {
        material.found=mode!=1;
        material.base=mode==0?nullptr:&base;
        base.defined=mode!=2;
        base.texture=mode==3?nullptr:&texture;
        texture.error=mode==4;
        texture.data=mode==5?nullptr:data.Base();
        texture.bytes=mode==6?size_t(0x80000000u):data.TellPut();
        texture.reads=0;
        {
            CSheetExtended sheet(&material);
            CHECK(material.refs==1);
            CHECK(sheet.ValidSheetData()==(mode==7));
            CHECK(texture.reads==(mode>=5?1:0));
            if(mode==7)
            {
                CHECK(sheet.GetSheetSequenceCount()==1);
                CHECK(sheet.GetSequenceTimeSpan(0)==2);
                const auto *sample=sheet.GetSampleForSequence(0,1,0,false);
                CHECK(sample->m_TextureCoordData[0].m_fLeft_U0==0.125f);
                CHECK(sample->m_TextureCoordData[0].m_fBottom_V0==0.875f);
            }
        }
        CHECK(material.refs==0);
    }
    material.found=true;
    for(int d=-1;d<=2;++d)for(int b=-1;b<=2;++b)
    {
        dual.Integer(d);blend.Integer(b);
        CHECK(CSheetExtended::IsMaterialDualSequence(&material)==(d!=0));
        CHECK(CSheetExtended::IsMaterialSeparateAlphaColorMaterial(&material)==(d!=0 && b==1));
    }
    dual.Integer(1);blend.Integer(1);
    dual.defined=false;
    CHECK(!CSheetExtended::IsMaterialDualSequence(&material));
    CHECK(!CSheetExtended::IsMaterialSeparateAlphaColorMaterial(&material));
    dual.defined=true;blend.defined=false;
    CHECK(!CSheetExtended::IsMaterialSeparateAlphaColorMaterial(&material));
    material.found=false;
    CHECK(!CSheetExtended::IsMaterialDualSequence(&material));
    puts("PASS: native sheet material loading, ownership, invalid resources and sequence flags");
}
