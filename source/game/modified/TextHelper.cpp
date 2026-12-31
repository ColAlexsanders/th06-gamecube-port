#include "TextHelper.hpp"
#include "GameErrorContext.hpp"
#include "GameWindow.hpp"
#include "Supervisor.hpp"
#include "i18n.hpp"

#include "thirdparty/sjis_converter.h"
#include "../../platform/platform.h"
#include <algorithm>
#include <cstring>
#include <stdio.h>
#include <stdlib.h>

TextHelper::TextHelper()
{
    //    this->format = (D3DFORMAT)-1;
    //    this->width = 0;
    //    this->height = 0;
    //    this->hdc = 0;
    //    this->gdiObj2 = 0;
    //    this->gdiObj = 0;
    //    this->buffer = NULL;
}

#define TEXT_BUFFER_HEIGHT 64

// Extended to initialize all globals for text helper
ZunResult TextHelper::CreateTextBuffer()
{
    platform_fontInit();

    g_TextBufferSurface = new Surface();
    g_TextBufferSurface->width         = GAME_WINDOW_WIDTH;
    g_TextBufferSurface->height        = TEXT_BUFFER_HEIGHT;
    g_TextBufferSurface->bytesPerPixel = 4; /* RGBA32 */
    g_TextBufferSurface->pitch         = GAME_WINDOW_WIDTH * 4;
    g_TextBufferSurface->pixels        = calloc(g_TextBufferSurface->pitch * g_TextBufferSurface->height, 1);

    return ZUN_SUCCESS;
}

bool TextHelper::InvertAlpha(int32_t x, int32_t y, int32_t spriteWidth, int32_t fontHeight)
{
    uint8_t *bufferCursor;
    int32_t gradientArea;
    int32_t i = 0;  

    gradientArea = spriteWidth * fontHeight;

    // In D3D EoSD this function mostly inverts the alpha, but on A1R5G5B5 surfaces specifically it also
    //   creates a gradient. D3D EoSD will always attempt to create an A1R5G5B5 surface for the text buffer,
    //   will only attempt use other formats as a fallback, and in those cases the text will be bugged anyway.
    //   As part of the port from GDI to SDL_ttf, we've converted the text buffer surface to always be RGBA32
    //   and no longer need the alpha inversion, but we still want that gradient to be applied

    for (bufferCursor = (uint8_t *)g_TextBufferSurface->pixels; i < gradientArea; i++, bufferCursor += 4)
    {
        if (bufferCursor[3]) // A
        {
            bufferCursor[0] = bufferCursor[0] - bufferCursor[0] * i / gradientArea / 2; // R
            bufferCursor[1] = bufferCursor[1] - bufferCursor[1] * i / gradientArea / 2; // G
            bufferCursor[2] = bufferCursor[2] - bufferCursor[2] * i / gradientArea / 4; // B
        }
    }

    return true;
}

// Text strings in asset files are encoded using Shift_JIS. This allows RenderTextToTexture to handle both UTF-8 and
// Shift_JIS. This also does not check for overlong encoding, but that shouldn't matter
bool isUTF8Encoded(const char *string)
{
#define UTF8_1BYTE_MASK 0x80
#define UTF8_2BYTE_MASK 0xE0
#define UTF8_3BYTE_MASK 0xF0
#define UTF8_4BYTE_MASK 0xF8

#define UTF8_2NDBYTE_MASK 0xC0

// 0xxx xxxx
#define UTF8_1BYTE_PREFIX 0x00
// 110x xxxx
#define UTF8_2BYTE_PREFIX 0xC0
// 1110 xxxx
#define UTF8_3BYTE_PREFIX 0xE0
// 1111 0xxx
#define UTF8_4BYTE_PREFIX 0xF0

// 10xx xxxx
#define UTF8_2NDBYTE_PREFIX 0x80

    bool isMultiByteParse = false;
    int codepointLen = 0;

    while (*string != '\0')
    {
        unsigned char c = *(unsigned char *)string;

        if (!isMultiByteParse)
        {
            if ((c & UTF8_1BYTE_MASK) != UTF8_1BYTE_PREFIX)
            {
                isMultiByteParse = true;

                if ((c & UTF8_2BYTE_MASK) == UTF8_2BYTE_PREFIX)
                    codepointLen = 1;
                else if ((c & UTF8_3BYTE_MASK) == UTF8_3BYTE_PREFIX)
                    codepointLen = 2;
                else if ((c & UTF8_4BYTE_MASK) == UTF8_4BYTE_PREFIX)
                    codepointLen = 3;
                else
                    return false;
            }
        }
        else
        {
            if ((c & UTF8_2NDBYTE_MASK) != UTF8_2NDBYTE_PREFIX)
                return false;

            if (--codepointLen == 0)
                isMultiByteParse = false;
        }

        string++;
    }

    return true;

#undef UTF8_1BYTE_MASK
#undef UTF8_2BYTE_MASK
#undef UTF8_3BYTE_MASK
#undef UTF8_4BYTE_MASK

#undef UTF8_2NDBYTE_MASK

#undef UTF8_1BYTE_PREFIX
#undef UTF8_2BYTE_PREFIX
#undef UTF8_3BYTE_PREFIX
#undef UTF8_4BYTE_PREFIX

#undef UTF8_2NDBYTE_PREFIX
}

void SurfaceOverwriteBlend(Surface *srcSurface, Surface *dstSurface, uint32_t x)
{
    // Source surface is A8R8G8B8
    // Dest surface is RGBA32
    // We want to overwrite dest unless source has alpha 0

    uint32_t *srcData = (uint32_t *)srcSurface->pixels;
    uint8_t *dstData = (uint8_t *)dstSurface->pixels;

    for (int i = 0; i < srcSurface->height; i++)
    {
        for (int j = 0; j < srcSurface->width; j++)
        {
            if ((srcData[j] & 0xFF00'0000) != 0)
            {
                dstData[i * dstSurface->pitch + (x + j) * 4] = (srcData[j] >> 16) & 0xFF;
                dstData[i * dstSurface->pitch + (x + j) * 4 + 1] = (srcData[j] >> 8) & 0xFF;
                dstData[i * dstSurface->pitch + (x + j) * 4 + 2] = srcData[j] & 0xFF;
                dstData[i * dstSurface->pitch + (x + j) * 4 + 3] = (srcData[j] >> 24) & 0xFF;
            }
        }

        srcData += srcSurface->pitch / 4;
    }
}

void TextHelper::RenderTextToTexture(int32_t xPos, int32_t yPos, int32_t spriteWidth, int32_t spriteHeight, int32_t fontHeight,
                                     int32_t fontWidth, ZunColor textColor, ZunColor shadowColor, const char *string,
                                     TextureData *outTexture)
{
    char convertedText[1024];
    Rect finalCopyDst;
    Rect finalCopySrc;
    Rect shadowRect;
    Rect textRect;

    /*
     * Font rendering stub - SDL_ttf not available on GameCube
     * Text rendering is deferred until a font system is implemented
     */
    if (!isUTF8Encoded(string))
    {
        char *utf8 = sjis2utf8(string);
        strcpy(convertedText, utf8);
        free(utf8);
    }
    else
    {
        strcpy(convertedText, string);
    }

    /*
     * Stub: text rendering not yet implemented
     * Real implementation would use a bitmap font atlas or FreeType port
     */
    (void)xPos;
    (void)yPos;
    (void)spriteWidth;
    (void)spriteHeight;
    (void)fontHeight;
    (void)fontWidth;
    (void)textColor;
    (void)shadowColor;
    (void)string;
    (void)outTexture;
    (void)convertedText;
    (void)finalCopyDst;
    (void)finalCopySrc;
    (void)shadowRect;
    (void)textRect;
    (void)shadowColor;
    (void)textColor;

    /*
     * TODO: Implement font rendering with bitmap font atlas
     * This requires either:
     * 1. Pre-baking a bitmap font atlas offline
     * 2. Porting FreeType to devkitPPC
     */
}

// Extended to free all globals for text helper
void TextHelper::ReleaseTextBuffer()
{
    /* Font cleanup stub - no SDL_ttf on GameCube */
    if (g_TextBufferSurface != NULL)
    {
        free(g_TextBufferSurface->pixels);
        g_TextBufferSurface->pixels = NULL;
        delete g_TextBufferSurface;
        g_TextBufferSurface = NULL;
    }

    return;
}
