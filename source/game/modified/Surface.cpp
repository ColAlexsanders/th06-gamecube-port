#include "Surface.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "thirdparty/stb_image.h"

#include <cstdlib>
#include <cstring>

Surface *SurfaceCreate(uint32_t width, uint32_t height, uint8_t bytesPerPixel)
{
    Surface *surface = (Surface *)std::malloc(sizeof(Surface));
    if (surface == NULL)
    {
        return NULL;
    }

    surface->width = width;
    surface->height = height;
    surface->pitch = width * bytesPerPixel;
    surface->bytesPerPixel = bytesPerPixel;
    surface->pixels = std::malloc((size_t)surface->pitch * height);
    if (surface->pixels == NULL)
    {
        std::free(surface);
        return NULL;
    }

    return surface;
}

void SurfaceFree(Surface *surface)
{
    if (surface == NULL)
    {
        return;
    }

    std::free(surface->pixels);
    std::free(surface);
}

/*
 * Decodes a PNG or JPEG held in memory (the archives hand us raw bytes, so there is
 * no filename to sniff). Always returns 32-bit RGBA, since that is what the texture
 * upload path wants.
 */
Surface *SurfaceLoadFromMemory(const uint8_t *data, uint32_t size)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_uc *pixels = stbi_load_from_memory((const stbi_uc *)data, (int)size, &width, &height, &channels, 4);
    if (pixels == NULL)
    {
        return NULL;
    }

    Surface *surface = SurfaceCreate((uint32_t)width, (uint32_t)height, 4);
    if (surface == NULL)
    {
        stbi_image_free(pixels);
        return NULL;
    }

    std::memcpy(surface->pixels, pixels, (size_t)width * height * 4);
    stbi_image_free(pixels);

    return surface;
}

/*
 * Converts surfaces between the ANM texture formats. 8-bit formats store plain
 * RGB/RGBA bytes; the 16-bit formats store packed RGBA5551, RGB565, and RGBA4444
 * values in native uint16_t order for the GfxInterface upload path.
 */
Surface *SurfaceConvertFormat(Surface *src, uint32_t format)
{
    if (src == NULL || src->pixels == NULL)
    {
        return NULL;
    }

    if (src->bytesPerPixel != 3 && src->bytesPerPixel != 4)
    {
        return NULL;
    }

    uint8_t dstBytesPerPixel;
    switch (format)
    {
    case TEX_FMT_A8R8G8B8:
        dstBytesPerPixel = 4;
        break;
    case TEX_FMT_R8G8B8:
        dstBytesPerPixel = 3;
        break;
    case TEX_FMT_A1R5G5B5:
    case TEX_FMT_R5G6B5:
    case TEX_FMT_A4R4G4B4:
        dstBytesPerPixel = 2;
        break;
    default:
        return NULL;
    }

    Surface *dst = SurfaceCreate(src->width, src->height, dstBytesPerPixel);
    if (dst == NULL)
    {
        return NULL;
    }

    for (uint32_t y = 0; y < src->height; y++)
    {
        const uint8_t *srcRow = (const uint8_t *)src->pixels + (size_t)y * src->pitch;
        uint8_t *dstRow = (uint8_t *)dst->pixels + (size_t)y * dst->pitch;

        for (uint32_t x = 0; x < src->width; x++)
        {
            const uint8_t *srcPixel = srcRow + (size_t)x * src->bytesPerPixel;
            uint8_t r = srcPixel[0];
            uint8_t g = srcPixel[1];
            uint8_t b = srcPixel[2];
            uint8_t a = src->bytesPerPixel == 4 ? srcPixel[3] : 0xFF;

            if (format == TEX_FMT_A8R8G8B8)
            {
                dstRow[x * 4 + 0] = r;
                dstRow[x * 4 + 1] = g;
                dstRow[x * 4 + 2] = b;
                dstRow[x * 4 + 3] = a;
            }
            else if (format == TEX_FMT_R8G8B8)
            {
                dstRow[x * 3 + 0] = r;
                dstRow[x * 3 + 1] = g;
                dstRow[x * 3 + 2] = b;
            }
            else
            {
                uint16_t packed;
                if (format == TEX_FMT_A1R5G5B5)
                {
                    packed = (uint16_t)(((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | (a >> 7));
                }
                else if (format == TEX_FMT_R5G6B5)
                {
                    packed = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
                }
                else
                {
                    packed = (uint16_t)(((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) | (a >> 4));
                }
                std::memcpy(dstRow + (size_t)x * 2, &packed, sizeof(packed));
            }
        }
    }

    return dst;
}
