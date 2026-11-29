#include "mathlib/polygon.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
static uint32_t state=0x12349876;
static float Random() {state=1664525*state+1013904223;return float(state>>8)/16777216.0f;}
int main(int argc,char **argv)
{
    if(argc!=2)return 2;
    FILE *out=fopen(argv[1],"wb");if(!out)return 3;
    for(int side=0;side<2;++side) {
        Vector square[4]={Vector(0,0,0),Vector(1,0,0),Vector(1,1,0),Vector(0,1,0)};
        CUtlVector<Vector> exact(square,4,4);
        SimplifyPolygon(&exact,Vector(0,0,-1),side?0.50000006f:0.5f);
        if(exact.Count()!=(side?0:4))return 9;
    }
    for(int test=0;test<5000;++test)
    {
        Vector storage[16];int count=test%17;
        float sign=test%2?1.0f:-1.0f;
        Vector normal(test%3==0?sign:0,test%3==1?sign:0,test%3==2?sign:0);
        float threshold=(test%8==0)?0.0f:(test%8==1)?-1.0f:Random()*2;
        for(int i=0;i<count;++i) {
            float angle=float(i)*6.28318530718f/(count?count:1);
            float radius=(test%3==0 && i%2)?0.4f:1.0f;
            storage[i]=Vector(cosf(angle)*radius,sinf(angle)*radius,0);
            if(test%11==0)storage[i]=Vector(float(i),0,0);
            if(test%13==0 && i>0)storage[i]=storage[i-1];
        }
        for(int i=0;i<count;++i) {
            Vector p=storage[i];
            if(test%3==0)storage[i]=Vector(2,p.x+32,p.y-16);
            else if(test%3==1)storage[i]=Vector(p.y-16,2,p.x+32);
            else storage[i]=Vector(p.x+32,p.y-16,2);
        }
        Vector original[16];for(int i=0;i<count;++i)original[i]=storage[i];
        CUtlVector<Vector> points(storage,16,count);
        SimplifyPolygon(&points,normal,threshold);
        if(points.Count()>count)return 4;
        if((count<3 || threshold<=0) && points.Count()!=count)return 5;
        // Every output vertex must remain an ordered subset of the input.
        int cursor=0;
        for(int i=0;i<points.Count();++i) {
            while(cursor<count && (original[cursor]-points[i]).LengthSqr()!=0)++cursor;
            if(cursor==count)return 6;
            ++cursor;
        }
        float record[49]={};record[0]=float(points.Count());
        for(int i=0;i<points.Count();++i)for(int j=0;j<3;++j)record[1+3*i+j]=points[i][j];
        if(fwrite(record,sizeof(record),1,out)!=1)return 7;
    }
    if(fclose(out))return 8;
    puts("Polygon simplification: 5000 fixtures, count and ordered-subset invariants passed.");
}
