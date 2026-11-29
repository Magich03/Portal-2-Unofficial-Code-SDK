#include "vtf_image_storage.h"

namespace
{
// Cube vertex identities in texture-corner order: bottom-left, top-left,
// top-right, bottom-right. Skybox images use a different face orientation.
constexpr int cubeVertices[6][4] = {{5,1,0,4},{2,6,7,3},{7,6,0,1},{2,3,5,4},{3,7,1,5},{4,0,6,2}};
constexpr int skyVertices[6][4] = {{7,6,5,4},{0,1,2,3},{3,2,6,7},{4,5,1,0},{6,2,1,5},{3,7,4,0}};
struct Point {int x,y;};
Point Corner(int index,int side)
{
    return {(index==2||index==3)?side-1:0,(index==0||index==3)?side-1:0};
}
Point EdgePoint(int corner,int distance,int side)
{
    Point a=Corner(corner,side),b=Corner((corner+1)%4,side);
    return {a.x+(b.x-a.x)*distance/(side-1),a.y+(b.y-a.y)*distance/(side-1)};
}
uint8 *Pixel(CVTFImageStorage &image,int frame,int face,int mip,Point p,int side)
{
    return image.ImageData(frame,face,mip)+(p.y*side+p.x)*4;
}
void Blend(uint8 **pixels,int count)
{
    for(int c=0;c<4;++c){int sum=0;for(int i=0;i<count;++i)sum+=pixels[i][c];
        for(int i=0;i<count;++i)pixels[i][c]=static_cast<uint8>(sum/count);}
}
}
bool CVTFImageStorage::MatchCubeMapBorders(int stage,ImageFormat finalFormat,bool skybox)
{
    // The PC entry point only modifies RGBA source pixels. In particular,
    // already-compressed images are returned unchanged by the native guard.
    if(Format()!=IMAGE_FORMAT_RGBA8888 || !IsCubeMap())return true;
    const bool dxt=finalFormat==IMAGE_FORMAT_DXT1||finalFormat==IMAGE_FORMAT_DXT5;
    if((stage==1 && dxt)||(stage!=1 && !dxt))return true;
    if(!ImageData())return false;
    const auto &vertices=skybox?skyVertices:cubeVertices;
    for(int mip=0;mip<MipCount();++mip) {
        int side,height,depth;ComputeMipLevelDimensions(mip,&side,&height,&depth);
        for(int frame=0;frame<FrameCount();++frame) {
            // Every edge is matched once, when its later-numbered face is seen.
            if(side>2)for(int face=0;face<6;++face)for(int edge=0;edge<4;++edge)
            for(int other=0;other<face;++other)for(int otherEdge=0;otherEdge<4;++otherEdge) {
                const int a=vertices[face][edge],b=vertices[face][(edge+1)%4];
                const int c=vertices[other][otherEdge],d=vertices[other][(otherEdge+1)%4];
                if(!((a==c&&b==d)||(a==d&&b==c)))continue;
                for(int i=1;i<side-1;++i) {
                    uint8 *pixels[]={Pixel(*this,frame,face,mip,EdgePoint(edge,i,side),side),
                        Pixel(*this,frame,other,mip,EdgePoint(otherEdge,a==c?i:side-1-i,side),side)};
                    Blend(pixels,2);
                }
            }
            // Vertex order matters at the 1x1 mip where corners share pixels.
            for(int vertex=0;vertex<8;++vertex) {
                uint8 *pixels[3];int count=0;
                for(int face=0;face<6;++face)for(int corner=0;corner<4;++corner)
                    if(vertices[face][corner]==vertex)
                        pixels[count++]=Pixel(*this,frame,face,mip,Corner(corner,side),side);
                Blend(pixels,3);
            }
        }
    }
    return true;
}
