#include "mathlib/ssemath.h"
#include <cstdio>
#include <cstring>
#include <cmath>

static unsigned state=93277;
static float Random()
{
    state=state*1664525u+1013904223u;
    return (float(state>>8)-8388608.0f)/8192.0f;
}

int main(int argc,char **argv)
{
    static_assert(sizeof(KDop32_t)==128,"KDop layout");
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(argc>1&&!out)return 1;
    for(int test=0;test<10000;++test)
    {
        Vector points[33];
        int count=test%34;
        for(int i=0;i<count;++i)points[i].Init(Random(),Random(),Random());
        KDop32_t full,split,first,second;
        full.CreateFromPointSet(points,count);
        split.Init();split.AddPointSet(points,count/2);split.AddPointSet(points+count/2,count-count/2);
        first.CreateFromPointSet(points,count/2);second.CreateFromPointSet(points+count/2,count-count/2);
        first|=second;
        if(std::memcmp(&full,&split,sizeof(full))||std::memcmp(&full,&first,sizeof(full)))return 2;
        if(full.IsEmpty()!=(count==0))return 3;
        KDop32_t saved=full;
        full.AddPointSet(nullptr,0);full.AddPointSet(nullptr,-1);
        if(std::memcmp(&full,&saved,sizeof(full)))return 4;
        for(int group=0;group<4;++group)for(int lane=0;lane<4;++lane)
        {
            double low=FLT_MAX,high=-FLT_MAX;
            for(int i=0;i<count;++i)
            {
                double projection=double(points[i].x)*SubFloat(g_KDop32XDirs[group],lane)
                    +double(points[i].y)*SubFloat(g_KDop32YDirs[group],lane)
                    +double(points[i].z)*SubFloat(g_KDop32ZDirs[group],lane);
                if(projection<low)low=projection;
                if(projection>high)high=projection;
            }
            if(std::fabs(low-SubFloat(full.m_Mins[group],lane))>0.0003 ||
               std::fabs(high-SubFloat(full.m_Maxes[group],lane))>0.0003)return 5;
        }
        for(int i=0;i<count;++i)
        {
            KDop32_t point;point.CreateFromPointSet(points+i,1);
            if(!full.Intersects(point)||!point.Intersects(full))return 6;
        }
        if(out&&std::fwrite(&full,sizeof(full),1,out)!=1)return 7;
    }
    Vector origin(0,0,0),far(10,10,10);
    KDop32_t a,b;a.CreateFromPointSet(&origin,1);b.CreateFromPointSet(&far,1);
    if(a.Intersects(b)||b.Intersects(a)||!a.Intersects(a))return 8;
    b.Init();if(a.Intersects(b)||b.Intersects(a))return 9;
    if(out&&std::fclose(out))return 10;
    std::puts("KDop: 10000 point sets, scalar bounds, incremental/union equivalence, empty inputs and intersection checks passed.");
    return 0;
}
