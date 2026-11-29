#include "bitmap/floatbitmap.h"

FloatBitMap_t::FloatBitMap_t(int width, int height, int depth, int mask)
{
    Init(width, height, depth, mask);
}

FloatBitMap_t::FloatBitMap_t(const FloatBitMap_t *source)
{
    if (source)
    {
        Init(source->NumCols(), source->NumRows(), source->NumSlices(), FBM_ATTR_RGBA_MASK);
        LoadFromFloatBitmap(source);
    }
}

void FloatBitMap_t::Shutdown()
{
    Purge();
}

void FloatBitMap_t::Clear(float red, float green, float blue, float alpha)
{
    const PixRGBAF value = { red, green, blue, alpha };
    for (int z = 0; z < NumSlices(); ++z)
        for (int y = 0; y < NumRows(); ++y)
            for (int x = 0; x < NumCols(); ++x)
                WritePixelRGBAF(x, y, z, value);
}

void FloatBitMap_t::SetChannel(int component, float value)
{
    if (component < FBM_ATTR_RED || component >= FBM_ATTR_COUNT) return;
    for (int z = 0; z < NumSlices(); ++z)
        for (int y = 0; y < NumRows(); ++y)
            for (int x = 0; x < NumCols(); ++x)
                Pixel(x, y, z, component) = value;
}

void FloatBitMap_t::LoadFromFloatBitmap(const FloatBitMap_t *source)
{
    if (!source || NumCols() != source->NumCols() || NumRows() != source->NumRows() || NumSlices() != source->NumSlices())
        return;
    for (int component = 0; component < FBM_ATTR_COUNT; ++component)
    {
        if (!HasAttributeData(static_cast<FBMAttribute_t>(component)))
            FillAttr(component, component == FBM_ATTR_ALPHA ? 1.0f : 0.0f);
        else if (!source->HasAttributeData(static_cast<FBMAttribute_t>(component)))
            // Expand constant source channels rather than copying a full image
            // from the source's four-float constant allocation.
            FillAttr(component, source->ConstantValue(component));
        else if (source != this)
            CopyAttrFrom(*source, component);
    }
}
