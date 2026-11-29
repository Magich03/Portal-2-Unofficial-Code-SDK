#pragma once

// Internal source-library entry point with failure reporting for VTF staging.
// The engine-facing legacy entry point retains its original void signature.
namespace ImageLoader
{
bool EncodeNormalDXT5(const unsigned char *source, unsigned char *destination, int width, int height);
bool EncodeATIxN(const unsigned char *source, unsigned char *destination, int width, int height, bool twoChannels);
}
