#pragma once
#include "materialsystem/imesh.h"
#include "render_context_test_interface.h"
#include "wireframe_mesh_test_interface.h"
class DrawingContext final : public TestRenderContext
{
public:
    WireframeTestMesh mesh;
    IMaterial *bound=nullptr;
    int begins=0, ends=0, releases=0;
    void BeginRender() override { ++begins; }
    void EndRender() override { ++ends; }
    int Release() override { ++releases; return 0; }
    ICallQueue *GetCallQueue() override { return nullptr; }
    void Bind(IMaterial *material,void *proxyData) override { if(proxyData)std::abort(); bound=material; }
    IMesh *GetDynamicMesh(bool buffered,IMesh *v,IMesh *i,IMaterial *m) override
    { if(!buffered || v || i || m || !bound)std::abort(); return &mesh; }
};

class MaterialService final : public TestMaterialSystem
{
public:
    TestIMaterial material[4];
    int calls=0;
    DrawingContext context;
    IMatRenderContext *GetRenderContext() override { return &context; }
    IMaterial *CreateMaterial(const char *name,KeyValues *values) override
    {
        const char *names[]={"__utilWireframe","__utilWireframeIgnoreZ","__utilVertexColor","__utilVertexColorIgnoreZ"};
        const int index=calls%4;
        if(strcmp(name,names[index]) || strcmp(values->GetName(),index<2?"wireframe":"unlitgeneric") ||
            values->GetInt("$vertexcolor")!=1 || values->GetInt("$vertexalpha")!=(index?1:0) ||
            values->GetInt("$ignorez")!=((index&1)?1:0))
        {std::fprintf(stderr,"Unexpected utility material definition: %s\n",name);std::abort();}
        values->deleteThis();++calls;return &material[index];
    }
};

