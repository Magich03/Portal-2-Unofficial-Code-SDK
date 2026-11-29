#include "mathlib/polygon.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
static uint32_t state=0xbadcafe;
static float Random() {state=1664525*state+1013904223;return float(state>>8)/16777216.0f;}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int test=0;test<2000;++test)
    {
        Vector storage[16],original[16];int count=test%17;
        bool optimal=(test/17)%2!=0;
        const float thresholds[]={0,0.001f,0.05f,0.5f,5.0f};
        float threshold=thresholds[(test/34)%5];
        for(int i=0;i<count;++i) {
            float angle=float(i)*6.28318530718f/count;
            float radius=0.5f+Random();
            storage[i]=Vector(cosf(angle)*radius,sinf(angle)*radius,0);
            original[i]=storage[i];
        }
        CUtlVector<Vector> points(storage,16,count);
        SimplifyPolygonQEM(&points,Vector(0,0,1),threshold,optimal);
        if(points.Count()>count || points.Count()<(count<4?count:4))return 4;
        if(count<=4 && points.Count()!=count)return 5;
        for(int i=0;i<points.Count();++i) {
            if(!std::isfinite(points[i].x)||!std::isfinite(points[i].y)||!std::isfinite(points[i].z))return 6;
            if(!optimal) {
                bool found=false;for(int j=0;j<count;++j)if((points[i]-original[j]).LengthSqr()==0)found=true;
                if(!found)return 7;
            }
        }
        float record[49]={};record[0]=float(points.Count());
        for(int i=0;i<points.Count();++i)for(int j=0;j<3;++j)record[1+3*i+j]=points[i][j];
        if(fwrite(record,sizeof(record),1,out)!=1)return 8;
    }
    if(fclose(out))return 9;
    puts("Polygon QEM: 2000 fixtures, vertex floor, finite points and endpoint membership passed.");
}
