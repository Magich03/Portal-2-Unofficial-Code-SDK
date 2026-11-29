#include "bitmap/imageformat.h"

namespace ImageLoader
{
// Define the arithmetic halving used by the reference even for nonpositive
// dimensions, without relying on a platform's signed right-shift behavior.
static int Half(int value)
{
    return value/2-(value<0 && value%2!=0);
}

void GetMipMapLevelDimensions(int *width,int *height,int levels)
{
    while(levels>0 && !(*width==1 && *height==1))
    {
        *width=Half(*width);
        *height=Half(*height);
        if(*width<1)*width=1;
        if(*height<1)*height=1;
        --levels;
    }
}

void GetMipMapLevelDimensions(int &width,int &height,int &depth,int levels)
{
    while(levels>0 && (width>1 || height>1 || depth>1))
    {
        width=Half(width);
        height=Half(height);
        depth=Half(depth);
        --levels;
    }
    // Unlike the two-dimensional overload, this clamps even at level zero.
    if(width<=1)width=1;
    if(height<=1)height=1;
    if(depth<=1)depth=1;
}

int GetNumMipMapLevels(int width,int height,int depth)
{
    if(depth<=0)depth=1;
    if(width<1 || height<1)return 0;
    int levels=1;
    while(width!=1 || height!=1 || depth!=1)
    {
        width=width>1?width/2:1;
        height=height>1?height/2:1;
        depth=depth>1?depth/2:1;
        ++levels;
    }
    return levels;
}
}
