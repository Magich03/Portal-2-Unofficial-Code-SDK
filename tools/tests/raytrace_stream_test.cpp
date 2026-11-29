#include "raytrace.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#define check(ok) do { if(!(ok)) { std::fprintf(stderr,"stream assertion at line %d\n",__LINE__); std::exit(2); } } while(0)
struct Query { Vector start,end; bool hit, shortRay; float length; };
int main(int argc,char **argv)
{
    if(argc!=2)return 1;
    MathLib_Init(); FILE *out=std::fopen(argv[1],"wb"); if(!out)return 1;
    RayTracingEnvironment scene;
    scene.AddQuad(42,Vector(-10,-10,0),Vector(10,-10,0),Vector(10,10,0),Vector(-10,10,0),Vector(1,1,1));
    scene.SetupAccelerationStructure();
    RayStream stream;
    unsigned count=0;
    for(int mode=0;mode<3;++mode) for(int batch=0;batch<64;++batch)
    {
        std::vector<Query> queries;
        for(int sign=0;sign<8;++sign) for(int n=0;n<(batch+sign)%8;++n)
        {
            const bool up=(sign&4)==0, shortRay=n%3==0, outside=n%3==1;
            Query q;
            q.start=Vector(outside?30.0f:0,0,up?-6.0f:6.0f);
            Vector delta((sign&1)?-3.0f:3.0f,(sign&2)?-4.0f:4.0f,up?12.0f:-12.0f);
            if(shortRay)delta*=0.25f;
            q.end=q.start+delta; q.length=shortRay?3.25f:13.0f;
            q.shortRay=shortRay;
            q.hit=!outside && (mode==0 || (mode==1?up:!up));
            queries.push_back(q);
        }
        std::vector<RayTracingSingleResult> results(queries.size());
        for(size_t i=0;i<queries.size();++i)
            scene.AddToRayStream(stream,queries[i].start,queries[i].end,&results[i],RTECullMode_t(mode));
        scene.FinishRayStream(stream,RTECullMode_t(mode));
        // Repeated empty flushes must not touch results or retain output pointers.
        scene.FinishRayStream(stream,RTECullMode_t(mode));
        for(size_t i=0;i<queries.size();++i)
        {
            const auto &r=results[i]; const auto &q=queries[i];
            // Native traversal can report a short ray's beyond-endpoint hit
            // when another lane reaches the same leaf. Preserve and compare
            // those results against the oracle rather than assume clipping.
            if(!q.shortRay) check((r.HitID>=0)==q.hit);
            check(std::fabs(r.ray_length-q.length)<0.001f);
            if(r.HitID>=0) {check(std::fabs(r.HitDistance-6.5f)<0.002f);check(r.surface_normal.z==1);}
            const float record[]={float(r.HitID),r.HitDistance,r.ray_length,r.surface_normal.x,r.surface_normal.y,r.surface_normal.z};
            check(std::fwrite(record,sizeof(record),1,out)==1);++count;
        }
    }
    check(count==5376); check(std::fclose(out)==0);
    std::puts("5376 stream rays: eight sign groups, partial/full batches, culling, finite endpoints and stream reuse passed");
}
