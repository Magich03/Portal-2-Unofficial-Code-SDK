#include "mathlib/mathlib.h"
#include "mathlib/vplane.h"
#include <cstdio>
#include <cmath>

static unsigned state=837221;
static float Random(){state=state*1664525u+1013904223u;return float(state>>8)/16777216.0f;}
static bool Inside(const VPlane *planes,const Vector &point)
{
    for(int i=0;i<6;++i)if(planes[i].DistTo(point)<-0.002f)return false;
    return true;
}
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    for(int test=0;test<5000;++test)
    {
        float yaw=Random()*6.28f,pitch=Random()*3.0f-1.5f,roll=Random()*6.28f;
        Vector f(std::cos(pitch)*std::cos(yaw),std::cos(pitch)*std::sin(yaw),std::sin(pitch));
        Vector r(std::sin(yaw),-std::cos(yaw),0),u=CrossProduct(r,f);
        r=r*std::cos(roll)+u*std::sin(roll);u=CrossProduct(r,f);
        Vector origin(Random()*200-100,Random()*200-100,Random()*200-100);
        float nearZ=1+Random()*10,farZ=nearZ+100+Random()*500;
        float fovX=20+Random()*130,fovY=20+Random()*130;
        float left=-1-Random()*20,right=1+Random()*30,bottom=-1-Random()*40,top=1+Random()*25;
        VPlane perspective[6],ortho[6];
        GeneratePerspectiveFrustum(origin,f,r,u,nearZ,farZ,fovX,fovY,perspective);
        GenerateOrthoFrustum(origin,f,r,u,left,right,bottom,top,nearZ,farZ,ortho);
        const float z=(nearZ+farZ)*0.5f;
        const float tx=float(std::tan(double(fovX)*3.141592653589793/360.0));
        const float ty=float(std::tan(double(fovY)*3.141592653589793/360.0));
        for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y)
        {
            if(!Inside(perspective,origin+f*z+r*(x*tx*z*0.9f)+u*(y*ty*z*0.9f)))return 2;
            float px=(left+right)*0.5f+x*(right-left)*0.45f;
            float py=(bottom+top)*0.5f+y*(top-bottom)*0.45f;
            if(!Inside(ortho,origin+f*z+r*px+u*py))return 3;
        }
        Vector outsidePerspective[]={origin+f*z+r*(tx*z*1.1f),origin+f*z-r*(tx*z*1.1f),
            origin+f*z+u*(ty*z*1.1f),origin+f*z-u*(ty*z*1.1f),origin+f*(nearZ-0.5f),origin+f*(farZ+1)};
        Vector outsideOrtho[]={origin+f*z+r*(right+1),origin+f*z+r*(left-1),
            origin+f*z+u*(top+1),origin+f*z+u*(bottom-1),origin+f*(nearZ-0.5f),origin+f*(farZ+1)};
        for(int i=0;i<6;++i)
        {
            if(Inside(perspective,outsidePerspective[i])||Inside(ortho,outsideOrtho[i]))return 4;
            if(std::fabs(perspective[i].m_Normal.Length()-1)>1e-6||std::fabs(ortho[i].m_Normal.Length()-1)>1e-6)return 5;
        }
        if(out&&(std::fwrite(perspective,sizeof(perspective),1,out)!=1||std::fwrite(ortho,sizeof(ortho),1,out)!=1))return 6;
    }
    if(out&&std::fclose(out))return 7;
    std::puts("Frustum generation: 5000 camera poses, normalized planes, interior grids and all six exterior faces passed.");
    return 0;
}
