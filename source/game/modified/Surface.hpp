/* Surface.hpp */
#pragma once
#include <stdint.h>

/*
 * Pixel formats used by ANM textures and by SurfaceConvertFormat. On this port A8R8G8B8
 * means 4 bytes in R,G,B,A order and R8G8B8 means 3 bytes; hardware byte order and
 * swizzling belong to the GX upload path.
 */
#define TEX_FMT_UNKNOWN 0u
#define TEX_FMT_A8R8G8B8 1u
#define TEX_FMT_A1R5G5B5 2u
#define TEX_FMT_R5G6B5 3u
#define TEX_FMT_R8G8B8 4u
#define TEX_FMT_A4R4G4B4 5u

struct Surface
{
    uint32_t width;
    uint32_t height;
    uint32_t pitch;          /* bytes per row */
    uint8_t bytesPerPixel;
    void *pixels;
};

struct Rect
{
    int32_t x, y, w, h;
};

Surface *SurfaceCreate(uint32_t width, uint32_t height, uint8_t bytesPerPixel);
void SurfaceFree(Surface *surface);
Surface *SurfaceLoadFromMemory(const uint8_t *data, uint32_t size);
Surface *SurfaceConvertFormat(Surface *src, uint32_t format);

