#include "mathlib/mathlib.h"
#include <cstdio>
#include <cmath>
static unsigned state=0x85672341;
static float Random() {state=1664525*state+1013904223;return (float(state>>8)/16777216.0f-.5f)*20;}
static bool Same(const Vector &a,const Vector &b) {return a.x==b.x && a.y==b.y && a.z==b.z;}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int test=0;test<5000;++test)
    {
        Vector p1(Random(),Random(),Random()),p2(Random(),Random(),Random());
        Vector p3(Random(),Random(),Random()),p4(Random(),Random(),Random());
        if(test%11==0)p2=p1;
        if(test%11==1)p4=p3;
        if(test%11==2) {p1=Vector(0,0,0);p2=Vector(1,0,0);p3=Vector(0,1,0);p4=Vector(1,1,0);}
        if(test%11==3) {p1=Vector(-1,0,0);p2=Vector(1,0,0);p3=Vector(0,-1,0);p4=Vector(0,1,0);}
        if(test%11==4) {p1=Vector(0,0,0);p2=Vector(1,0,0);p3=Vector(0,1,0);p4=Vector(1,1.001f,0);}
        if(test%11==5)p2=p1+Vector(.0000001f,0,0);
        const Vector sentinel1(91,92,93),sentinel2(94,95,96);
        bool baseline=false;float baseline1=0,baseline2=0;
        for(int mask=0;mask<4;++mask)
        {
            Vector a=sentinel1,b=sentinel2;float t1=97,t2=98;
            bool hit=CalcLineToLineIntersectionSegment(p1,p2,p3,p4,mask&1?&a:nullptr,mask&2?&b:nullptr,&t1,&t2);
            if(!hit && (t1!=97 || t2!=98))return 4;
            if((!hit || mask!=3) && (!Same(a,sentinel1) || !Same(b,sentinel2)))return 5;
            if(mask==0) {baseline=hit;baseline1=t1;baseline2=t2;}
            else if(hit!=baseline || t1!=baseline1 || t2!=baseline2)return 6;
            if(test%11<=2 && hit)return 7;
            if(test%11==3 && (!hit || t1!=.5f || t2!=.5f))return 8;
            if(test%11==3 && mask==3 && (!Same(a,Vector(0,0,0)) || !Same(b,Vector(0,0,0))))return 9;
            float record[9]={float(hit),t1,t2,a.x,a.y,a.z,b.x,b.y,b.z};
            for(float value:record)if(!std::isfinite(value))return 10;
            if(fwrite(record,sizeof(record),1,out)!=1)return 11;
        }
    }
    if(fclose(out))return 12;
    puts("Line intersection: 5000 geometries, four optional-point masks, failure preservation and crossing invariants passed.");
}
