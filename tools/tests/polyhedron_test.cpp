#include "mathlib/polyhedron.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>

static void require(bool ok, int line) { if(!ok) { std::fprintf(stderr,"Polyhedron assertion failed at line %d\n",line); std::exit(2); } }
#define check(condition) require((condition), __LINE__)
static unsigned seed=19283;
static float sample() { seed=seed*1664525u+1013904223u;return float(seed%10000)/100.0f; }
static void inspect(CPolyhedron *p, const Vector &expectedCenter, double expectedVolume, FILE *out, int expectedVertices=8, int expectedEdges=12, int expectedFaces=6)
{
    check(p!=nullptr);
    check(p->iVertexCount==expectedVertices && p->iLineCount==expectedEdges && p->iPolygonCount==expectedFaces && p->iIndexCount==2*expectedEdges);
    check(int(p->iVertexCount)-int(p->iLineCount)+int(p->iPolygonCount)==2);
    Vector interior(0,0,0);
    for(int i=0;i<p->iVertexCount;++i) interior+=p->pVertices[i];
    interior/=float(p->iVertexCount);
    Vector center=p->Center(), mins=p->pVertices[0],maxs=mins;
    for(int a=0;a<3;++a) check(std::fabs(center[a]-expectedCenter[a])<0.05);
    for(int i=0;i<p->iVertexCount;++i) for(int a=0;a<3;++a)
    { if(p->pVertices[i][a]<mins[a]) mins[a]=p->pVertices[i][a]; if(p->pVertices[i][a]>maxs[a]) maxs[a]=p->pVertices[i][a]; }
    std::vector<int> incidence(p->iLineCount,0);
    double volume=0;
    for(int i=0;i<p->iPolygonCount;++i)
    {
        const auto &face=p->pPolygons[i]; check(face.iIndexCount>=3);
        std::vector<Vector> vertices(face.iIndexCount);
        for(int j=0;j<face.iIndexCount;++j)
        {
            check(face.iFirstIndex+j<p->iIndexCount);
            const auto &index=p->pIndices[face.iFirstIndex+j];
            check(index.iLineIndex<p->iLineCount && index.iEndPointIndex<2);
            ++incidence[index.iLineIndex];
            const auto &edge=p->pLines[index.iLineIndex];
            check(edge.iPointIndices[0]<p->iVertexCount && edge.iPointIndices[1]<p->iVertexCount);
            vertices[j]=p->pVertices[edge.iPointIndices[index.iEndPointIndex]]-interior;
            const auto &next=p->pIndices[face.iFirstIndex+(j+1)%face.iIndexCount];
            check(next.iLineIndex<p->iLineCount && next.iEndPointIndex<2);
            check(edge.iPointIndices[index.iEndPointIndex]==p->pLines[next.iLineIndex].iPointIndices[1-next.iEndPointIndex]);
        }
        for(int j=1;j<face.iIndexCount-1;++j)
        {
            const Vector &a=vertices[0],&b=vertices[j],&c=vertices[j+1];
            double determinant=double(a.x)*(double(b.y)*c.z-double(b.z)*c.y)
                -double(a.y)*(double(b.x)*c.z-double(b.z)*c.x)+double(a.z)*(double(b.x)*c.y-double(b.y)*c.x);
            volume+=std::fabs(determinant)/6;
        }
    }
    for(int n:incidence) check(n==2);
    check(std::fabs(volume-expectedVolume)<0.002*expectedVolume);
    float result[]={center.x,center.y,center.z,mins.x,mins.y,mins.z,maxs.x,maxs.y,maxs.z,float(volume),float(p->iVertexCount),float(p->iLineCount),float(p->iPolygonCount)};
    check(std::fwrite(result,sizeof(result),1,out)==1);
}
int main(int argc,char **argv)
{
    if(argc!=2)return 1;MathLib_Init();FILE *out=std::fopen(argv[1],"wb");if(!out)return 1;
    for(int test=0;test<200;++test)
    {
        Vector center(sample()-50,sample()-50,sample()-50),extent(sample()+10,sample()+10,sample()+10),axes[3];
        matrix3x4_t rotation;AngleMatrix(QAngle(sample(),sample(),sample()),rotation);
        for(int a=0;a<3;++a)MatrixGetColumn(rotation,a,axes[a]);
        float planes[24];
        for(int a=0;a<3;++a)for(int side=0;side<2;++side)
        {
            Vector normal=axes[a]*(side?1.0f:-1.0f);int i=2*a+side;
            for(int k=0;k<3;++k)planes[4*i+k]=normal[k];
            planes[4*i+3]=DotProduct(normal,center)+extent[a];
        }
        CPolyhedron *p=GeneratePolyhedronFromPlanes(planes,6,0.001f,false);
        const double volume=8.0*extent.x*extent.y*extent.z;
        inspect(p,center,volume,out);
        float cut[]={axes[0].x,axes[0].y,axes[0].z,DotProduct(axes[0],center)};
        CPolyhedron *half=ClipPolyhedron(p,cut,1,0.001f,test%2!=0);
        inspect(half,center-axes[0]*(extent.x*0.5f),volume*0.5,out);
        half->Release();p->Release();
    }
    for(int test=0;test<40;++test)
    {
        float e=sample()+16;
        float n=1.0f/std::sqrt(3.0f);
        float tetra[]={-1,0,0,0, 0,-1,0,0, 0,0,-1,0, n,n,n,e*n};
        CPolyhedron *p=GeneratePolyhedronFromPlanes(tetra,4,0.001f,false);
        inspect(p,Vector(e/2,e/2,e/2),double(e)*e*e/6,out,4,6,4);
        p->Release();
        float box[]={1,0,0,e, -1,0,0,e, 0,1,0,e, 0,-1,0,e, 0,0,1,e, 0,0,-1,e};
        p=GeneratePolyhedronFromPlanes(box,6,0.001f,false);
        float cut[]={1.0f/std::sqrt(2.0f),1.0f/std::sqrt(2.0f),0,0};
        CPolyhedron *prism=ClipPolyhedron(p,cut,1,0.001f,false);
        inspect(prism,Vector(0,0,0),4.0*e*e*e,out,6,9,5);
        prism->Release();
        float outside[]={1,0,0,-e-10};
        check(ClipPolyhedron(p,outside,1,0.001f,false)==nullptr);
        float redundant[]={1,0,0,e+10};
        CPolyhedron *clone=ClipPolyhedron(p,redundant,1,0.001f,false);
        check(clone && clone!=p && clone->iVertexCount==p->iVertexCount);
        clone->Release();p->Release();
    }
    std::fclose(out);std::puts("480 boxes, halves, tetrahedra and triangular prisms: bounds, volume and topology passed");
}
