#pragma once

#include "AnmManager.hpp"
#include "ZunColor.hpp"
#include "ZunResult.hpp"
#include <stdint.h>

// #include <d3d8.h>

// struct FormatInfo
//{
//     D3DFORMAT format;
//     i32 bitCount;
//     u32 alphaMask;
//     u32 redMask;
//     u32 greenMask;
//     u32 blueMask;
// };
struct TextHelper
{
    static ZunResult CreateTextBuffer();
    static void ReleaseTextBuffer();
    static void RenderTextToTexture(int32_t xPos, int32_t yPos, int32_t spriteWidth, int32_t spriteHeight, int32_t fontHeight,
                                    int32_t fontWidth, ZunColor textColor, ZunColor shadowColor, const char *string,
                                    TextureData *outTexture);

    TextHelper();
    ~TextHelper();
    //    bool AllocateBufferWithFallback(i32 width, i32 height, D3DFORMAT format);
    //    bool TryAllocateBuffer(i32 width, i32 height, D3DFORMAT format);
    //    FormatInfo *GetFormatInfo(D3DFORMAT format);
    //    bool ReleaseBuffer() const;
    static bool InvertAlpha(int32_t x, int32_t y, int32_t spriteWidth, int32_t fontHeight);
    //    bool CopyTextToSurface(IDirect3DSurface8 *outSurface);

    //    D3DFORMAT format;
    int32_t width;
    int32_t height;
    uint32_t imageSizeInBytes;
    int32_t imageWidthInBytes;
    //    HDC hdc;
    //    HGDIOBJ gdiObj;
    //    HGDIOBJ gdiObj2;
    uint8_t *buffer;
};
