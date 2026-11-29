#include "mathlib/simdvectormatrix.h"

void CSIMDVectorMatrix::CreateFromCSOAAttributes(const CSOAContainer *source,
    int xAttribute, int yAttribute, int zAttribute)
{
    SetSize(source->NumCols(), source->NumRows());
    // Attributes contain padded groups of four floats. Preserve those lanes;
    // unlike RGBA image conversion this operation does not synthesize padding.
    for (int row = 0; row < source->NumRows(); ++row)
    {
        const fltx4 *x = static_cast<const fltx4 *>(source->ConstRowPtr(xAttribute, row));
        const fltx4 *y = static_cast<const fltx4 *>(source->ConstRowPtr(yAttribute, row));
        const fltx4 *z = static_cast<const fltx4 *>(source->ConstRowPtr(zAttribute, row));
        FourVectors *dest = m_pData + row*m_nPaddedWidth;
        for (int group = 0; group < source->NumQuadsPerRow(); ++group)
        {
            dest[group].x = x[group];
            dest[group].y = y[group];
            dest[group].z = z[group];
        }
    }
}
