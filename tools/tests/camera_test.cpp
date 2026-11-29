#include "mathlib/camera.h"
#include <cstdio>
#include <cmath>

static unsigned state=11213;
static float Random() { state=state*1664525u+1013904223u; return float(state>>16)/65536; }
static bool Near(float a, float b, float tolerance=1e-4f) { return std::fabs(a-b)<=tolerance; }
int main(int argc,char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    for(int i=0;i<5000;++i)
    {
        Camera_t camera;
        camera.m_origin.Init(Random()*100,Random()*100,Random()*100);
        camera.m_angles.Init(Random()*360-180,Random()*360-180,Random()*360-180);
        camera.m_flZNear=1+Random()*10;camera.m_flZFar=1000+Random()*9000;
        camera.m_flFOVX=30+Random()*100;
        const int width=640+i%1280,height=480+i%720;
        VMatrix view,projection,explicitProjection;
        matrix3x4_t compact,cameraMatrix,compactOnly;
        ComputeViewMatrix(&view,camera);
        ComputeViewMatrix(&compact,&cameraMatrix,camera);
        ComputeViewMatrix(&compactOnly,camera);
        ComputeProjectionMatrix(&projection,camera,width,height);
        ComputeProjectionMatrix(&explicitProjection,camera.m_flZNear,camera.m_flZFar,camera.m_flFOVX,float(width)/height);
        for(int r=0;r<4;++r)for(int c=0;c<4;++c)
            if(!Near(projection[r][c],explicitProjection[r][c])) return 2;
        for(int r=0;r<3;++r)for(int c=0;c<4;++c)
            if(!Near(compact[r][c],compactOnly[r][c])) return 3;
        Vector originInView;Vector3DMultiplyPosition(view,camera.m_origin,originInView);
        if(originInView.Length()>1e-3)return 4;
        Vector nearPoint,farPoint;
        Vector3DMultiplyPositionProjective(projection,Vector(0,0,-camera.m_flZNear),nearPoint);
        Vector3DMultiplyPositionProjective(projection,Vector(0,0,-camera.m_flZFar),farPoint);
        if(!Near(nearPoint.z,0)||!Near(farPoint.z,1))return 5;
        Vector forward,right,up;AngleVectors(camera.m_angles,&forward,&right,&up);
        Vector2D screen;ComputeScreenSpacePosition(&screen,camera.m_origin+forward*100,camera,width,height);
        if(!Near(screen.x,width*0.5f,0.02f)||!Near(screen.y,height*0.5f,0.02f))return 6;
        const float offsetX=(Random()-0.5f)*40,offsetY=(Random()-0.5f)*40;
        ComputeScreenSpacePosition(&screen,camera.m_origin+forward*100+right*offsetX+up*offsetY,camera,width,height);
        const double focal=width/(2*std::tan(double(camera.m_flFOVX)*M_PI/360));
        if(!Near(screen.x,float(width*0.5+focal*offsetX/100),0.02f)||
           !Near(screen.y,float(height*0.5-focal*offsetY/100),0.02f))return 9;
        if(out&&(std::fwrite(&view,sizeof(view),1,out)!=1||std::fwrite(&compact,sizeof(compact),1,out)!=1||
            std::fwrite(&cameraMatrix,sizeof(cameraMatrix),1,out)!=1||std::fwrite(&projection,sizeof(projection),1,out)!=1||
            std::fwrite(&screen,sizeof(screen),1,out)!=1))return 7;
    }
    if(out&&std::fclose(out))return 8;
    std::puts("Camera: 5000 view/projection cases, overload agreement, depth endpoints and center-screen checks passed.");
    return 0;
}
