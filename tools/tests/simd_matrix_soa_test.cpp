#include "mathlib/simdvectormatrix.h"
#include <cstdio>
#include <cstring>

int main(int argc, char **argv)
{
    FILE *out=argc>1?std::fopen(argv[1],"wb"):nullptr;
    if(!out)return 1;
    CSIMDVectorMatrix matrix;
    const int attrs[]={2,11,29};
    const int orders[][3]={{0,1,2},{2,0,1},{1,1,1}};
    for(int width=1;width<=65;++width)
    for(int height=1;height<=9;++height)
    {
        CSOAContainer source;
        for(int attr:attrs)source.SetAttributeType(attr,ATTRDATATYPE_FLOAT);
        source.AllocateData(width,height,2);
        int padded=(width+3)&~3;
        for(int slice=0;slice<2;++slice)
        for(int row=0;row<height;++row)
        for(int channel=0;channel<3;++channel)
        {
            float *data=source.RowPtr<float>(attrs[channel],row,slice);
            for(int col=0;col<padded;++col)
                data[col]=float(slice*100000+channel*10000+row*100+col)+0.25f;
        }
        for(const auto &order:orders)
        {
            matrix.CreateFromCSOAAttributes(&source,attrs[order[0]],attrs[order[1]],attrs[order[2]]);
            if(matrix.m_nWidth!=width || matrix.m_nHeight!=height || matrix.m_nPaddedWidth!=padded/4)return 2;
            for(int row=0;row<height;++row)
            for(int group=0;group<padded/4;++group)
            {
                const float *data=reinterpret_cast<const float *>(&matrix.CompoundElement(group,row));
                for(int channel=0;channel<3;++channel)
                for(int lane=0;lane<4;++lane)
                    if(data[channel*4+lane]!=float(order[channel]*10000+row*100+group*4+lane)+0.25f)return 3;
            }
            size_t bytes=size_t(padded)*height*12;
            if(std::fwrite(matrix.m_pData,bytes,1,out)!=1)return 4;
        }
        // Reuse dimensions, then force the next call to resize storage.
        CSIMDVectorMatrix copy; copy=matrix;
        if(std::memcmp(copy.m_pData,matrix.m_pData,size_t(padded)*height*12))return 5;
        matrix.SetSize(1,1);
    }
    CSOAContainer empty;
    matrix.CreateFromCSOAAttributes(&empty,2,11,29);
    if(matrix.m_nWidth || matrix.m_nHeight || matrix.m_nPaddedWidth || matrix.m_pData)return 6;
    if(std::fclose(out))return 7;
    std::puts("SOA vector matrix: 585 shapes, 3 attribute orders, all padded lanes, first slice, reuse/resizing and empty source passed.");
    return 0;
}
