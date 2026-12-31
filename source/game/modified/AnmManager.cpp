#include "AnmManager.hpp"
#include "FileSystem.hpp"
#include "GameErrorContext.hpp"
#include "Rng.hpp"
#include "Supervisor.hpp"
#include "TextHelper.hpp"
#include "ZunMath.hpp"
#include "i18n.hpp"
#include "utils.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <stdint.h>

static VertexTex1Xyzrhw g_PrimitivesToDrawVertexBuf[4];
static VertexTex1DiffuseXyzrhw g_PrimitivesToDrawNoVertexBuf[4];
static VertexTex1DiffuseXyz g_PrimitivesToDrawUnknown[4];
AnmManager *g_AnmManager;

/* Texture format tables map ANM TEX_FMT values to GfxInterface upload formats. */
static const PixelFormat g_TextureFormatTypeGfxMapping[6] = {
    static_cast<PixelFormat>(0), PIXEL_RGBA, PIXEL_RGBA, PIXEL_RGB, PIXEL_RGB, PIXEL_RGBA};

static const PixelDataType g_TextureFormatTypeMapping[6] = {
    static_cast<PixelDataType>(0), PIXEL_UNSIGNED_BYTE, PIXEL_UNSIGNED_SHORT_5_5_5_1,
    PIXEL_UNSIGNED_SHORT_5_6_5, PIXEL_UNSIGNED_BYTE, PIXEL_UNSIGNED_SHORT_4_4_4_4};

static const uint8_t g_TextureFormatBytesPerPixel[6] = {0, 4, 2, 2, 3, 2};

/* Resize a loaded texture to the dimensions reported by its ANM entry. */
static Surface *ResizeSurfaceNearest(Surface *src, uint32_t width, uint32_t height)
{
    if (src == NULL || src->pixels == NULL || width == 0 || height == 0 || src->bytesPerPixel == 0)
    {
        return NULL;
    }

    Surface *dst = SurfaceCreate(width, height, src->bytesPerPixel);
    if (dst == NULL)
    {
        return NULL;
    }

    for (uint32_t y = 0; y < height; y++)
    {
        uint32_t srcY = (uint32_t)(((uint64_t)y * src->height) / height);
        if (srcY >= src->height)
        {
            srcY = src->height - 1;
        }

        const uint8_t *srcRow = (const uint8_t *)src->pixels + (size_t)srcY * src->pitch;
        uint8_t *dstRow = (uint8_t *)dst->pixels + (size_t)y * dst->pitch;

        for (uint32_t x = 0; x < width; x++)
        {
            uint32_t srcX = (uint32_t)(((uint64_t)x * src->width) / width);
            if (srcX >= src->width)
            {
                srcX = src->width - 1;
            }

            std::memcpy(dstRow + (size_t)x * dst->bytesPerPixel,
                        srcRow + (size_t)srcX * src->bytesPerPixel, dst->bytesPerPixel);
        }
    }

    return dst;
}

AnmManager::AnmManager()
{
    std::memset(this, 0, sizeof(AnmManager));
    this->maybeLoadedSpriteCount = 0;
    ClearVertexBuffer();

    for (int32_t spriteIndex = 0; spriteIndex < ARRAY_SIZE_SIGNED(this->sprites); spriteIndex++)
    {
        this->sprites[spriteIndex].sourceFileIndex = -1;
    }

    g_PrimitivesToDrawVertexBuf[3].position.w = 1.0f;
    g_PrimitivesToDrawVertexBuf[2].position.w = g_PrimitivesToDrawVertexBuf[3].position.w;
    g_PrimitivesToDrawVertexBuf[1].position.w = g_PrimitivesToDrawVertexBuf[2].position.w;
    g_PrimitivesToDrawVertexBuf[0].position.w = g_PrimitivesToDrawVertexBuf[1].position.w;
    g_PrimitivesToDrawVertexBuf[0].textureUV.x = 0.0f;
    g_PrimitivesToDrawVertexBuf[0].textureUV.y = 0.0f;
    g_PrimitivesToDrawVertexBuf[1].textureUV.x = 1.0f;
    g_PrimitivesToDrawVertexBuf[1].textureUV.y = 0.0f;
    g_PrimitivesToDrawVertexBuf[2].textureUV.x = 0.0f;
    g_PrimitivesToDrawVertexBuf[2].textureUV.y = 1.0f;
    g_PrimitivesToDrawVertexBuf[3].textureUV.x = 1.0f;
    g_PrimitivesToDrawVertexBuf[3].textureUV.y = 1.0f;

    g_PrimitivesToDrawNoVertexBuf[3].position.w = 1.0f;
    g_PrimitivesToDrawNoVertexBuf[2].position.w = g_PrimitivesToDrawNoVertexBuf[3].position.w;
    g_PrimitivesToDrawNoVertexBuf[1].position.w = g_PrimitivesToDrawNoVertexBuf[2].position.w;
    g_PrimitivesToDrawNoVertexBuf[0].position.w = g_PrimitivesToDrawNoVertexBuf[1].position.w;
    g_PrimitivesToDrawNoVertexBuf[0].textureUV.x = 0.0f;
    g_PrimitivesToDrawNoVertexBuf[0].textureUV.y = 0.0f;
    g_PrimitivesToDrawNoVertexBuf[1].textureUV.x = 1.0f;
    g_PrimitivesToDrawNoVertexBuf[1].textureUV.y = 0.0f;
    g_PrimitivesToDrawNoVertexBuf[2].textureUV.x = 0.0f;
    g_PrimitivesToDrawNoVertexBuf[2].textureUV.y = 1.0f;
    g_PrimitivesToDrawNoVertexBuf[3].textureUV.x = 1.0f;
    g_PrimitivesToDrawNoVertexBuf[3].textureUV.y = 1.0f;

    this->currentBlendMode = 0;
    this->projectionMode = PROJECTION_MODE_PERSPECTIVE;
    this->dirtyFlags = 0;

    for (uint32_t i = 0; i < ARRAY_SIZE_SIGNED(this->transformMatrices); i++)
    {
        this->transformMatrices[i].Identity();
        this->dirtyTransformMatrices[i].Identity();
    }
}

AnmManager::~AnmManager()
{
    if (this->dummyTextureHandle != 0)
    {
        if (g_GfxBackend != NULL)
        {
            g_GfxBackend->DeleteTexture(this->dummyTextureHandle);
        }
        this->dummyTextureHandle = 0;
    }
}

void AnmManager::CreateTextureObject()
{
    this->currentTextureHandle = g_GfxBackend->CreateTexture();
    g_GfxBackend->BindTexture(this->currentTextureHandle);

    g_GfxBackend->SetTextureFilter();
}

Surface *AnmManager::LoadToSurfaceWithFormat(const char *filename, uint32_t format, uint8_t **fileData)
{
    if (filename == NULL)
    {
        return NULL;
    }

    uint8_t *data = FileSystem::OpenPath(filename, 0);
    if (data == NULL)
    {
        return NULL;
    }

    Surface *decoded = SurfaceLoadFromMemory(data, g_LastFileSize);
    if (decoded == NULL)
    {
        std::free(data);
        return NULL;
    }

    Surface *converted = ::SurfaceConvertFormat(decoded, format);
    SurfaceFree(decoded);
    if (converted == NULL)
    {
        std::free(data);
        return NULL;
    }

    if (fileData != NULL)
    {
        *fileData = data;
    }
    else
    {
        std::free(data);
    }

    return converted;
}

uint8_t *AnmManager::ExtractSurfacePixels(Surface *src, uint8_t pixelDepth)
{
    if (src == NULL || src->pixels == NULL || src->width == 0 || src->height == 0 || pixelDepth == 0)
    {
        return NULL;
    }

    const uint32_t dstPitch = src->width * pixelDepth;
    uint8_t *pixelData = new uint8_t[(size_t)dstPitch * src->height];
    uint8_t *dstPtr = pixelData;
    const uint8_t *srcPtr = (const uint8_t *)src->pixels;

    for (uint32_t i = 0; i < src->height; i++)
    {
        uint32_t copyBytes = dstPitch;
        if (copyBytes > src->pitch)
        {
            copyBytes = src->pitch;
        }

        std::memcpy(dstPtr, srcPtr, copyBytes);
        if (copyBytes < dstPitch)
        {
            std::memset(dstPtr + copyBytes, 0, dstPitch - copyBytes);
        }

        dstPtr += dstPitch;
        srcPtr += src->pitch;
    }

    return pixelData;
}

void AnmManager::FlipSurface(Surface *surface)
{
    if (surface == NULL || surface->pixels == NULL || surface->height < 2 || surface->pitch == 0)
    {
        return;
    }

    uint8_t *copyBuf = new uint8_t[surface->pitch];

    for (uint32_t y = 0; y < surface->height / 2; y++)
    {
        uint8_t *lowRow = (uint8_t *)surface->pixels + (size_t)y * surface->pitch;
        uint8_t *highRow = (uint8_t *)surface->pixels + (size_t)(surface->height - 1 - y) * surface->pitch;

        std::memcpy(copyBuf, lowRow, surface->pitch);
        std::memcpy(lowRow, highRow, surface->pitch);
        std::memcpy(highRow, copyBuf, surface->pitch);
    }

    delete[] copyBuf;
}

void AnmManager::ReleaseSurfaces(void)
{
    for (int32_t idx = 0; idx < ARRAY_SIZE_SIGNED(this->surfaces); idx++)
    {
        if (this->surfaces[idx] != NULL)
        {
            SurfaceFree(this->surfaces[idx]);
            this->surfaces[idx] = NULL;
        }
    }
}

void AnmManager::ReleaseSurface(int32_t surfaceIdx)
{
    if (surfaceIdx < 0 || surfaceIdx >= ARRAY_SIZE_SIGNED(this->surfaces))
    {
        return;
    }

    if (this->surfaces[surfaceIdx] != NULL)
    {
        SurfaceFree(this->surfaces[surfaceIdx]);
        this->surfaces[surfaceIdx] = NULL;
    }
}

ZunResult AnmManager::LoadSurface(int32_t surfaceIdx, const char *path)
{
    if (surfaceIdx < 0 || surfaceIdx >= ARRAY_SIZE_SIGNED(this->surfaces) || path == NULL)
    {
        return ZUN_ERROR;
    }

    if (this->surfaces[surfaceIdx] != NULL)
    {
        this->ReleaseSurface(surfaceIdx);
    }

    this->surfaces[surfaceIdx] = LoadToSurfaceWithFormat(path, TEX_FMT_R8G8B8, NULL);

    if (this->surfaces[surfaceIdx] == NULL)
    {
        return ZUN_ERROR;
    }

    return ZUN_SUCCESS;
}

ZunResult AnmManager::LoadTexture(int32_t textureIdx, const char *textureName, int32_t textureFormat, ZunColor colorKey)
{
    (void)colorKey;

    if (textureIdx < 0 || textureIdx >= ARRAY_SIZE_SIGNED(this->textures) || textureName == NULL)
    {
        return ZUN_ERROR;
    }

    this->ReleaseTexture(textureIdx);

    if (((g_Supervisor.cfg.opts >> GCOS_FORCE_16BIT_COLOR_MODE) & 1) != 0)
    {
        if (textureFormat == TEX_FMT_A8R8G8B8 || textureFormat == TEX_FMT_UNKNOWN)
        {
            textureFormat = TEX_FMT_A4R4G4B4;
        }
        else if (textureFormat == TEX_FMT_R8G8B8)
        {
            textureFormat = TEX_FMT_R5G6B5;
        }
    }

    if (textureFormat <= TEX_FMT_UNKNOWN || textureFormat >= ARRAY_SIZE_SIGNED(g_TextureFormatBytesPerPixel))
    {
        return ZUN_ERROR;
    }

    uint8_t *surfaceFileData = NULL;
    Surface *textureSurface =
        LoadToSurfaceWithFormat(textureName, (uint32_t)textureFormat, &surfaceFileData);
    this->textures[textureIdx].fileData = surfaceFileData;

    if (textureSurface == NULL)
    {
        return ZUN_ERROR;
    }

    const AnmRawEntry *entry = this->anmFiles[textureIdx];
    if (entry != NULL)
    {
        int32_t entryWidth = entry->width;
        int32_t entryHeight = entry->height;
        if (entryWidth > 0 && entryHeight > 0 &&
            (textureSurface->width != (uint32_t)entryWidth || textureSurface->height != (uint32_t)entryHeight))
        {
            Surface *resized = ResizeSurfaceNearest(textureSurface, (uint32_t)entryWidth, (uint32_t)entryHeight);
            if (resized == NULL)
            {
                SurfaceFree(textureSurface);
                return ZUN_ERROR;
            }
            SurfaceFree(textureSurface);
            textureSurface = resized;
        }
    }

    CreateTextureObject();
    while (g_GfxBackend->HasError())
    {
    }

    uint8_t *rawTextureData = ExtractSurfacePixels(textureSurface, g_TextureFormatBytesPerPixel[textureFormat]);
    if (rawTextureData == NULL)
    {
        SurfaceFree(textureSurface);
        return ZUN_ERROR;
    }

    this->textures[textureIdx].handle = this->currentTextureHandle;
    this->textures[textureIdx].textureData = rawTextureData;
    this->textures[textureIdx].width = textureSurface->width;
    this->textures[textureIdx].height = textureSurface->height;
    this->textures[textureIdx].format = textureFormat;

    g_GfxBackend->SetTextureImage(textureSurface->width, textureSurface->height,
                                  g_TextureFormatTypeGfxMapping[textureFormat],
                                  g_TextureFormatTypeMapping[textureFormat], rawTextureData);
    SurfaceFree(textureSurface);

    if (g_GfxBackend->HasError())
    {
        this->ReleaseTexture(textureIdx);
        return ZUN_ERROR;
    }

    return ZUN_SUCCESS;
}

ZunResult AnmManager::LoadTextureAlphaChannel(int32_t textureIdx, const char *textureName, int32_t textureFormat,
                                              ZunColor colorKey)
{
    (void)colorKey;

    if (textureIdx < 0 || textureIdx >= ARRAY_SIZE_SIGNED(this->textures) || textureName == NULL)
    {
        return ZUN_ERROR;
    }

    TextureData *textureDesc = this->textures + textureIdx;
    if (textureDesc->textureData == NULL)
    {
        return ZUN_ERROR;
    }

    if (textureDesc->format != TEX_FMT_A8R8G8B8 && textureDesc->format != TEX_FMT_A4R4G4B4 &&
        textureDesc->format != TEX_FMT_A1R5G5B5)
    {
        g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_UNK_TEX_FORMAT);
        return ZUN_ERROR;
    }

    Surface *alphaSurface = LoadToSurfaceWithFormat(textureName, (uint32_t)textureFormat, NULL);
    if (alphaSurface == NULL)
    {
        return ZUN_ERROR;
    }

    if (alphaSurface->width < textureDesc->width || alphaSurface->height < textureDesc->height ||
        (textureDesc->format == TEX_FMT_A8R8G8B8 && alphaSurface->bytesPerPixel != 4) ||
        (textureDesc->format != TEX_FMT_A8R8G8B8 && alphaSurface->bytesPerPixel != 2))
    {
        SurfaceFree(alphaSurface);
        return ZUN_ERROR;
    }

    uint8_t *dstData = (uint8_t *)textureDesc->textureData;
    const uint8_t *srcData = (const uint8_t *)alphaSurface->pixels;
    uint8_t *dstData8;
    const uint8_t *srcData8;
    uint16_t *dstData16;
    const uint16_t *srcData16;
    uint32_t x;
    uint32_t y;

    switch (textureDesc->format)
    {
    case TEX_FMT_A8R8G8B8:
        dstData8 = dstData;
        for (y = 0; y < textureDesc->height; y++)
        {
            srcData8 = srcData + (size_t)alphaSurface->pitch * y;
            for (x = 0; x < textureDesc->width; x++, srcData8 += 4, dstData8 += 4)
            {
                dstData8[3] = srcData8[0];
            }
        }
        break;

    case TEX_FMT_A1R5G5B5:
        dstData16 = (uint16_t *)dstData;
        for (y = 0; y < textureDesc->height; y++)
        {
            srcData16 = (const uint16_t *)(srcData + (size_t)alphaSurface->pitch * y);
            for (x = 0; x < textureDesc->width; x++, srcData16++, dstData16++)
            {
                *dstData16 &= 0xfffe;
                *dstData16 |= (*srcData16 & 0x8000) >> 15;
            }
        }
        break;

    case TEX_FMT_A4R4G4B4:
        dstData16 = (uint16_t *)dstData;
        for (y = 0; y < textureDesc->height; y++)
        {
            srcData16 = (const uint16_t *)(srcData + (size_t)alphaSurface->pitch * y);
            for (x = 0; x < textureDesc->width; x++, srcData16++, dstData16++)
            {
                *dstData16 &= 0xfff0;
                *dstData16 |= (*srcData16 & 0xf000) >> 12;
            }
        }
        break;
    }

    SurfaceFree(alphaSurface);

    this->SetCurrentTexture(this->textures[textureIdx].handle);
    g_GfxBackend->SetTextureImage(textureDesc->width, textureDesc->height, PIXEL_RGBA,
                                  g_TextureFormatTypeMapping[textureDesc->format], textureDesc->textureData);

    return ZUN_SUCCESS;
}

ZunResult AnmManager::CreateEmptyTexture(int32_t textureIdx, uint32_t width, uint32_t height, int32_t textureFormat)
{
    CreateTextureObject();

    this->textures[textureIdx].handle = this->currentTextureHandle;
    this->textures[textureIdx].width = BitCeil(width);
    this->textures[textureIdx].height = BitCeil(height);
    this->textures[textureIdx].format = textureFormat;

    g_GfxBackend->SetTextureImage(textures[textureIdx].width, textures[textureIdx].height,
                                  g_TextureFormatTypeGfxMapping[textureFormat],
                                  g_TextureFormatTypeMapping[textureFormat], NULL);

    return ZUN_SUCCESS;
}

ZunResult AnmManager::LoadAnm(int32_t anmIdx, const char *path, int32_t spriteIdxOffset)
{
    this->ReleaseAnm(anmIdx);
    this->anmFiles[anmIdx] = (AnmRawEntry *)FileSystem::OpenPath(path, 0);

    AnmRawEntry *anm = this->anmFiles[anmIdx];

    if (anm == NULL)
    {
        g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_SPRITE_CORRUPTED, path);
        return ZUN_ERROR;
    }

    anm->textureIdx = anmIdx;

    const char *anmName = (char *)((uint8_t *)anm + anm->nameOffset);

    // D3D seems to treat unknown texture format as a wildcard, but SDL treats it as an error
    //   This is a hack to avoid that for now
    if (anm->format == TEX_FMT_UNKNOWN)
    {
        anm->format = TEX_FMT_A8R8G8B8;
    }

    if (*anmName == '@')
    {
        this->CreateEmptyTexture(anm->textureIdx, anm->width, anm->height, anm->format);
    }
    else if (this->LoadTexture(anm->textureIdx, anmName, anm->format, anm->colorKey) != ZUN_SUCCESS)
    {
        g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_TEXTURE_CORRUPTED, anmName);
        return ZUN_ERROR;
    }

    if (anm->alphaNameOffset != 0)
    {
        anmName = (char *)((uint8_t *)anm + anm->alphaNameOffset);
        if (this->LoadTextureAlphaChannel(anm->textureIdx, anmName, anm->format, anm->colorKey) != ZUN_SUCCESS)
        {
            g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_TEXTURE_CORRUPTED, anmName);
            return ZUN_ERROR;
        }
    }

    anm->spriteIdxOffset = spriteIdxOffset;

    const LE<uint32_t> *curSpriteOffset = anm->spriteOffsets;

    int32_t index;
    const AnmRawSprite *rawSprite;

    for (index = 0; index < this->anmFiles[anmIdx]->numSprites; index++, curSpriteOffset++)
    {
        rawSprite = (AnmRawSprite *)((uint8_t *)anm + *curSpriteOffset);

        AnmLoadedSprite loadedSprite;
        loadedSprite.sourceFileIndex = this->anmFiles[anmIdx]->textureIdx;
        loadedSprite.startPixelInclusive.x = rawSprite->offset.x;
        loadedSprite.startPixelInclusive.y = rawSprite->offset.y;
        loadedSprite.endPixelInclusive.x = rawSprite->offset.x + rawSprite->size.x;
        loadedSprite.endPixelInclusive.y = rawSprite->offset.y + rawSprite->size.y;
        loadedSprite.textureWidth = (float)anm->width;
        loadedSprite.textureHeight = (float)anm->height;
        this->LoadSprite(rawSprite->id + spriteIdxOffset, &loadedSprite);
    }

    for (index = 0; index < anm->numScripts; index++, curSpriteOffset += 2)
    {
        this->scripts[curSpriteOffset[0] + spriteIdxOffset] = (AnmRawInstr *)((uint8_t *)anm + curSpriteOffset[1]);
        this->spriteIndices[curSpriteOffset[0] + spriteIdxOffset] = spriteIdxOffset;
    }

    this->anmFilesSpriteIndexOffsets[anmIdx] = spriteIdxOffset;

    return ZUN_SUCCESS;
}

void AnmManager::ReleaseAnm(int32_t anmIdx)
{
    if (this->anmFiles[anmIdx] != NULL)
    {
        const LE<int32_t> *spriteIdx;
        int32_t i;
        int32_t spriteIdxOffset = this->anmFilesSpriteIndexOffsets[anmIdx];
        const LE<uint32_t> *byteOffset = this->anmFiles[anmIdx]->spriteOffsets;
        for (i = 0; i < this->anmFiles[anmIdx]->numSprites; i++, byteOffset++)
        {
            spriteIdx = (LE<int32_t> *)((uint8_t *)this->anmFiles[anmIdx] + *byteOffset);
            memset(&this->sprites[*spriteIdx + spriteIdxOffset], 0,
                   sizeof(this->sprites[*spriteIdx + spriteIdxOffset]));
            this->sprites[*spriteIdx + spriteIdxOffset].sourceFileIndex = -1;
        }

        for (i = 0; i < this->anmFiles[anmIdx]->numScripts; i++, byteOffset += 2)
        {
            this->scripts[*byteOffset + spriteIdxOffset] = NULL;
            this->spriteIndices[*byteOffset + spriteIdxOffset] = 0;
        }
        this->anmFilesSpriteIndexOffsets[anmIdx] = 0;
        const AnmRawEntry *entry = this->anmFiles[anmIdx];
        this->ReleaseTexture(entry->textureIdx);
        AnmRawEntry *anmFilePtr = this->anmFiles[anmIdx];
        free(anmFilePtr);
        this->anmFiles[anmIdx] = 0;
        this->currentBlendMode = 0xff;
        this->currentTextureHandle = 0;
    }
}

void AnmManager::ReleaseTexture(int32_t textureIdx)
{
    if (this->textures[textureIdx].handle != 0)
    {
        if (this->currentTextureHandle == this->textures[textureIdx].handle)
        {
            this->currentTextureHandle = 0;
        }

        g_GfxBackend->DeleteTexture(this->textures[textureIdx].handle);

        this->textures[textureIdx].handle = 0;
    }

    free((void *)this->textures[textureIdx].fileData);
    this->textures[textureIdx].fileData = NULL;

    delete[] this->textures[textureIdx].textureData;
    this->textures[textureIdx].textureData = NULL;
}


void AnmManager::SetupVertexBuffer()
{
    this->vertexBufferContents[2].position.x = -128;
    this->vertexBufferContents[0].position.x = -128;
    this->vertexBufferContents[3].position.x = 128;
    this->vertexBufferContents[1].position.x = 128;

    this->vertexBufferContents[1].position.y = -128;
    this->vertexBufferContents[0].position.y = -128;
    this->vertexBufferContents[3].position.y = 128;
    this->vertexBufferContents[2].position.y = 128;

    this->vertexBufferContents[3].position.z = 0;
    this->vertexBufferContents[2].position.z = 0;
    this->vertexBufferContents[1].position.z = 0;
    this->vertexBufferContents[0].position.z = 0;

    this->vertexBufferContents[2].textureUV.x = 0;
    this->vertexBufferContents[0].textureUV.x = 0;
    this->vertexBufferContents[3].textureUV.x = 1;
    this->vertexBufferContents[1].textureUV.x = 1;
    this->vertexBufferContents[1].textureUV.y = 0;
    this->vertexBufferContents[0].textureUV.y = 0;
    this->vertexBufferContents[3].textureUV.y = 1;
    this->vertexBufferContents[2].textureUV.y = 1;

    g_PrimitivesToDrawUnknown[0].position = this->vertexBufferContents[0].position;
    g_PrimitivesToDrawUnknown[1].position = this->vertexBufferContents[1].position;
    g_PrimitivesToDrawUnknown[2].position = this->vertexBufferContents[2].position;
    g_PrimitivesToDrawUnknown[3].position = this->vertexBufferContents[3].position;

    g_PrimitivesToDrawUnknown[0].textureUV.x = this->vertexBufferContents[0].textureUV.x;
    g_PrimitivesToDrawUnknown[0].textureUV.y = this->vertexBufferContents[0].textureUV.y;
    g_PrimitivesToDrawUnknown[1].textureUV.x = this->vertexBufferContents[1].textureUV.x;
    g_PrimitivesToDrawUnknown[1].textureUV.y = this->vertexBufferContents[1].textureUV.y;
    g_PrimitivesToDrawUnknown[2].textureUV.x = this->vertexBufferContents[2].textureUV.x;
    g_PrimitivesToDrawUnknown[2].textureUV.y = this->vertexBufferContents[2].textureUV.y;
    g_PrimitivesToDrawUnknown[3].textureUV.x = this->vertexBufferContents[3].textureUV.x;
    g_PrimitivesToDrawUnknown[3].textureUV.y = this->vertexBufferContents[3].textureUV.y;

    //    RenderVertexInfo *buffer;

    if (((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1) == 0)
    {
        //        g_Supervisor.d3dDevice->CreateVertexBuffer(sizeof(this->vertexBufferContents), 0, D3DFVF_TEX1 |
        //        D3DFVF_XYZ,
        //                                                   D3DPOOL_MANAGED, &this->vertexBuffer);
        //
        //        this->vertexBuffer->Lock(0, 0, (BYTE **)&buffer, 0);
        //        memcpy(buffer, this->vertexBufferContents, sizeof(this->vertexBufferContents));
        //        this->vertexBuffer->Unlock();
        //
        //        g_Supervisor.d3dDevice->SetStreamSource(0, g_AnmManager->vertexBuffer, sizeof(RenderVertexInfo));
        this->SetAttributePointer(VERTEX_ARRAY_POSITION, sizeof(*vertexBufferContents),
                                  &this->vertexBufferContents[0].position);
        this->SetAttributePointer(VERTEX_ARRAY_TEX_COORD, sizeof(*vertexBufferContents),
                                  &this->vertexBufferContents[0].textureUV);
    }
}

void AnmManager::LoadSprite(uint32_t spriteIdx, const AnmLoadedSprite *sprite)
{
    this->sprites[spriteIdx] = *sprite;
    this->sprites[spriteIdx].spriteId = this->maybeLoadedSpriteCount++;

    // OpenGL texel centers are located at half coordinates and EoSD uses whole number-aligned UVs
    //   With linear filtering, a whole-numbered UV will pull equally from from the intended texel
    //   and the next one, which can cause very obvious visual artifacts and gaps on the edges of sprites.
    //   This prevents that, at the cost of flattening the sprite a tiny amount. If the option were added
    //   to use nearest filtering for textures, this offsetting would be able to be disabled.
    // Note that this is a quick and dirty fix and I have no idea if it breaks some assumption somewhere
    //   else in the ANM code, but it causes orthographic draws to look visually correct, so ¯\_(ツ)_/¯
    this->sprites[spriteIdx].uvStart.x =
        (this->sprites[spriteIdx].startPixelInclusive.x + 0.5f) / this->sprites[spriteIdx].textureWidth;
    this->sprites[spriteIdx].uvEnd.x =
        (this->sprites[spriteIdx].endPixelInclusive.x - 0.5f) / this->sprites[spriteIdx].textureWidth;
    this->sprites[spriteIdx].uvStart.y =
        (this->sprites[spriteIdx].startPixelInclusive.y + 0.5f) / this->sprites[spriteIdx].textureHeight;
    this->sprites[spriteIdx].uvEnd.y =
        (this->sprites[spriteIdx].endPixelInclusive.y - 0.5f) / this->sprites[spriteIdx].textureHeight;

    this->sprites[spriteIdx].widthPx =
        this->sprites[spriteIdx].endPixelInclusive.x - this->sprites[spriteIdx].startPixelInclusive.x;
    this->sprites[spriteIdx].heightPx =
        this->sprites[spriteIdx].endPixelInclusive.y - this->sprites[spriteIdx].startPixelInclusive.y;
}

ZunResult AnmManager::SetActiveSprite(AnmVm *vm, uint32_t sprite_index)
{
    if (this->sprites[sprite_index].sourceFileIndex < 0)
    {
        return ZUN_ERROR;
    }

    vm->activeSpriteIndex = (int16_t)sprite_index;
    vm->sprite = this->sprites + sprite_index;
    vm->matrix.Identity();
    vm->matrix.m[0][0] = vm->sprite->widthPx / vm->sprite->textureWidth;
    vm->matrix.m[1][1] = vm->sprite->heightPx / vm->sprite->textureHeight;

    return ZUN_SUCCESS;
}

void AnmManager::SetAndExecuteScript(AnmVm *vm, const AnmRawInstr *beginingOfScript)
{
    ZunTimer *timer;

    vm->flags.flip = 0;
    vm->Initialize();
    vm->beginingOfScript = beginingOfScript;
    vm->currentInstruction = vm->beginingOfScript;

    timer = &(vm->currentTimeInScript);
    timer->current = 0;
    timer->subFrame = 0.0;
    timer->previous = -999;

    vm->flags.isVisible = 0;
    if (beginingOfScript)
    {
        this->ExecuteScript(vm);
    }
}

void AnmManager::SetRenderStateForVm(const AnmVm *vm)
{
    if (this->currentBlendMode != vm->flags.blendMode)
    {
        this->FlushVertexBuffer();
        this->currentBlendMode = vm->flags.blendMode;
        if (this->currentBlendMode == AnmVmBlendMode_InvSrcAlpha)
        {
            g_GfxBackend->SetBlendMode(BLEND_INV_SRC_ALPHA);
            //            g_Supervisor.d3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        }
        else
        {
            g_GfxBackend->SetBlendMode(BLEND_ONE);
            //            g_Supervisor.d3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        }
    }

    if (((g_Supervisor.cfg.opts >> GCOS_USE_D3D_HW_TEXTURE_BLENDING) & 1) == 0)
    {
        this->SetColorOp(COMPONENT_RGB, (ColorOp)vm->flags.colorOp);
    }

    if (((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1) == 0)
    {
        this->SetTextureFactor(vm->color);
    }
    else
    {
        g_PrimitivesToDrawNoVertexBuf[0].diffuse = vm->color;
        g_PrimitivesToDrawNoVertexBuf[1].diffuse = vm->color;
        g_PrimitivesToDrawNoVertexBuf[2].diffuse = vm->color;
        g_PrimitivesToDrawNoVertexBuf[3].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[0].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[1].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[2].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[3].diffuse = vm->color;
    }

    this->SetDepthMask(!vm->flags.zWriteDisable);

    return;
}

void AnmManager::UpdateDirtyStates()
{
    while (this->dirtyFlags != 0)
    {
        uint32_t currFlagIndex = CountrZero(this->dirtyFlags);
        this->dirtyFlags &= ~(1 << currFlagIndex);

        // This would all be nicer if the enum was flag values rather than indices,
        //   but compilers just aren't able to deal with that in the switch statement :/
        switch (currFlagIndex)
        {
        case DIRTY_FOG:
            if (this->dirtyFogNear != this->fogNear || this->dirtyFogFar != this->fogFar)
            {
                this->fogNear = this->dirtyFogNear;
                this->fogFar = this->dirtyFogFar;
                g_GfxBackend->SetFogRange(this->fogNear, this->fogFar);
            }

            if (this->dirtyFogColor != this->fogColor)
            {
                this->fogColor = this->dirtyFogColor;
                g_GfxBackend->SetFogColor(this->fogColor);
            }

            break;
        case DIRTY_DEPTH_CONFIG:
            if (this->dirtyDepthMask != this->depthMask)
            {
                this->depthMask = this->dirtyDepthMask;
                g_GfxBackend->SetDepthMask(this->depthMask);
            }

            if (this->dirtyDepthFunc != this->depthFunc)
            {
                this->depthFunc = this->dirtyDepthFunc;

                g_GfxBackend->SetDepthFunc(this->depthFunc);
            }

            break;
        case DIRTY_VERTEX_ATTRIBUTE_ENABLE: {
            uint8_t changedAttributes = this->dirtyEnabledVertexAttributes ^ this->enabledVertexAttributes;
            this->enabledVertexAttributes = this->dirtyEnabledVertexAttributes;

            while (changedAttributes != 0)
            {
                uint8_t currBit = CountrZero(changedAttributes);
                g_GfxBackend->ToggleVertexAttribute(changedAttributes & (1 << currBit),
                                                    this->enabledVertexAttributes & (1 << currBit));
                changedAttributes &= ~(1 << currBit);
            }

            break;
        }
        case DIRTY_VERTEX_ATTRIBUTE_ARRAY:
            for (uint32_t i = 0; i < 3; i++)
            {
                if (!std::memcmp(&this->attribArrays[i], &this->dirtyAttribArrays[i], sizeof(*this->attribArrays)))
                {
                    continue;
                }

                this->attribArrays[i] = this->dirtyAttribArrays[i];

                g_GfxBackend->SetAttributePointer((VertexAttributeArrays)i, this->attribArrays[i].stride,
                                                  this->attribArrays[i].ptr);
            }

            break;
        case DIRTY_COLOR_OP:
            for (uint32_t i = 0; i < 2; i++)
            {
                if (this->colorOps[i] == this->dirtyColorOps[i])
                {
                    continue;
                }

                this->colorOps[i] = this->dirtyColorOps[i];

                g_GfxBackend->SetColorOp((TextureOpComponent)i, this->colorOps[i]);
            }

            break;
        case DIRTY_TEXTURE_FACTOR:
            this->textureFactor = this->dirtytTextureFactor;
            g_GfxBackend->SetTextureFactor(this->textureFactor);
            break;
        case DIRTY_MODEL_MATRIX:
        case DIRTY_VIEW_MATRIX:
        case DIRTY_PROJECTION_MATRIX:
        case DIRTY_TEXTURE_MATRIX:
            std::memcpy(&this->transformMatrices[currFlagIndex - DIRTY_MODEL_MATRIX],
                        &this->dirtyTransformMatrices[currFlagIndex - DIRTY_MODEL_MATRIX],
                        sizeof(*this->transformMatrices));
            g_GfxBackend->SetTransformMatrix((TransformMatrix)(currFlagIndex - DIRTY_MODEL_MATRIX),
                                             this->transformMatrices[currFlagIndex - DIRTY_MODEL_MATRIX]);
        }
    }
}

ZunResult AnmManager::DrawOrthographic(const AnmVm *vm, bool roundToPixel)
{
    float triangleX1, triangleX2, triangleY1, triangleY2;
    if (roundToPixel)
    {
        // In the original D3D code, 0.5 was subtracted from the final position here to center on D3D
        //   pixels. This has been changed to round to OpenGL pixels. See comment in inverseViewportMatrix()
        //   for a more detailed explanation and porting notes.

        g_PrimitivesToDrawVertexBuf[0].position.x = rintf(g_PrimitivesToDrawVertexBuf[0].position.x);
        g_PrimitivesToDrawVertexBuf[2].position.x = g_PrimitivesToDrawVertexBuf[0].position.x;
        g_PrimitivesToDrawVertexBuf[1].position.x = rintf(g_PrimitivesToDrawVertexBuf[1].position.x);
        g_PrimitivesToDrawVertexBuf[3].position.x = g_PrimitivesToDrawVertexBuf[1].position.x;
        g_PrimitivesToDrawVertexBuf[0].position.y = rintf(g_PrimitivesToDrawVertexBuf[0].position.y);
        g_PrimitivesToDrawVertexBuf[1].position.y = g_PrimitivesToDrawVertexBuf[0].position.y;
        g_PrimitivesToDrawVertexBuf[2].position.y = rintf(g_PrimitivesToDrawVertexBuf[2].position.y);
        g_PrimitivesToDrawVertexBuf[3].position.y = g_PrimitivesToDrawVertexBuf[2].position.y;
    }
    g_PrimitivesToDrawVertexBuf[0].position.z = g_PrimitivesToDrawVertexBuf[1].position.z =
        g_PrimitivesToDrawVertexBuf[2].position.z = g_PrimitivesToDrawVertexBuf[3].position.z = vm->pos.z;

    triangleX1 = ZUN_MAX(g_PrimitivesToDrawVertexBuf[0].position.x, g_PrimitivesToDrawVertexBuf[1].position.x);
    triangleX1 = ZUN_MAX(g_PrimitivesToDrawVertexBuf[2].position.x, triangleX1);
    triangleX1 = ZUN_MAX(g_PrimitivesToDrawVertexBuf[3].position.x, triangleX1);

    triangleY1 = ZUN_MAX(g_PrimitivesToDrawVertexBuf[0].position.y, g_PrimitivesToDrawVertexBuf[1].position.y);
    triangleY1 = ZUN_MAX(g_PrimitivesToDrawVertexBuf[2].position.y, triangleY1);
    triangleY1 = ZUN_MAX(g_PrimitivesToDrawVertexBuf[3].position.y, triangleY1);

    triangleX2 = ZUN_MIN(g_PrimitivesToDrawVertexBuf[0].position.x, g_PrimitivesToDrawVertexBuf[1].position.x);
    triangleX2 = ZUN_MIN(g_PrimitivesToDrawVertexBuf[2].position.x, triangleX2);
    triangleX2 = ZUN_MIN(g_PrimitivesToDrawVertexBuf[3].position.x, triangleX2);

    triangleY2 = ZUN_MIN(g_PrimitivesToDrawVertexBuf[0].position.y, g_PrimitivesToDrawVertexBuf[1].position.y);
    triangleY2 = ZUN_MIN(g_PrimitivesToDrawVertexBuf[2].position.y, triangleY2);
    triangleY2 = ZUN_MIN(g_PrimitivesToDrawVertexBuf[3].position.y, triangleY2);

    if (triangleX1 < g_Supervisor.viewport.x || triangleY1 < g_Supervisor.viewport.y ||
        triangleX2 > (g_Supervisor.viewport.x + g_Supervisor.viewport.width) ||
        triangleY2 > (g_Supervisor.viewport.y + g_Supervisor.viewport.height))
    {
        return ZUN_SUCCESS;
    }

    if (this->currentSprite != vm->sprite)
    {
        this->currentSprite = vm->sprite;
        g_PrimitivesToDrawVertexBuf[0].textureUV.x = g_PrimitivesToDrawVertexBuf[2].textureUV.x =
            vm->sprite->uvStart.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawVertexBuf[1].textureUV.x = g_PrimitivesToDrawVertexBuf[3].textureUV.x =
            vm->sprite->uvEnd.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawVertexBuf[0].textureUV.y = g_PrimitivesToDrawVertexBuf[1].textureUV.y =
            vm->sprite->uvStart.y + vm->uvScrollPos.y;
        g_PrimitivesToDrawVertexBuf[2].textureUV.y = g_PrimitivesToDrawVertexBuf[3].textureUV.y =
            vm->sprite->uvEnd.y + vm->uvScrollPos.y;

        this->SetCurrentTexture(this->textures[vm->sprite->sourceFileIndex].handle);
    }

    if (((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1) == 0)
    {
        this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD);
    }
    else
    {
        this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD | VERTEX_ATTR_DIFFUSE);
    }

    this->SetRenderStateForVm(vm);

    this->SetProjectionMode(PROJECTION_MODE_ORTHOGRAPHIC);

    //    if (roundToPixel)
    //    {
    //        g_glFuncTable.glMatrixMode(GL_MODELVIEW);
    //        g_glFuncTable.glTranslatef(0.5f, 0.5f, 0.0f);
    //    }

    if (((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1) == 0)
    {
        this->AddSpriteToDrawBuffer(g_PrimitivesToDrawVertexBuf);
        /*this->SetAttributePointer(VERTEX_ARRAY_POSITION, sizeof(*g_PrimitivesToDrawVertexBuf),
                                  &g_PrimitivesToDrawVertexBuf[0].position);
        this->SetAttributePointer(VERTEX_ARRAY_TEX_COORD, sizeof(*g_PrimitivesToDrawVertexBuf),
                                  &g_PrimitivesToDrawVertexBuf[0].textureUV);*/

        //        g_Supervisor.d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, g_PrimitivesToDrawVertexBuf, 0x18);
    }
    else
    {
        g_PrimitivesToDrawNoVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[0].position.x;
        g_PrimitivesToDrawNoVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[0].position.y;
        g_PrimitivesToDrawNoVertexBuf[0].position.z = g_PrimitivesToDrawVertexBuf[0].position.z;
        g_PrimitivesToDrawNoVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[1].position.x;
        g_PrimitivesToDrawNoVertexBuf[1].position.y = g_PrimitivesToDrawVertexBuf[1].position.y;
        g_PrimitivesToDrawNoVertexBuf[1].position.z = g_PrimitivesToDrawVertexBuf[1].position.z;
        g_PrimitivesToDrawNoVertexBuf[2].position.x = g_PrimitivesToDrawVertexBuf[2].position.x;
        g_PrimitivesToDrawNoVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[2].position.y;
        g_PrimitivesToDrawNoVertexBuf[2].position.z = g_PrimitivesToDrawVertexBuf[2].position.z;
        g_PrimitivesToDrawNoVertexBuf[3].position.x = g_PrimitivesToDrawVertexBuf[3].position.x;
        g_PrimitivesToDrawNoVertexBuf[3].position.y = g_PrimitivesToDrawVertexBuf[3].position.y;
        g_PrimitivesToDrawNoVertexBuf[3].position.z = g_PrimitivesToDrawVertexBuf[3].position.z;
        g_PrimitivesToDrawNoVertexBuf[0].textureUV.x = g_PrimitivesToDrawNoVertexBuf[2].textureUV.x =
            vm->sprite->uvStart.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawNoVertexBuf[1].textureUV.x = g_PrimitivesToDrawNoVertexBuf[3].textureUV.x =
            vm->sprite->uvEnd.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawNoVertexBuf[0].textureUV.y = g_PrimitivesToDrawNoVertexBuf[1].textureUV.y =
            vm->sprite->uvStart.y + vm->uvScrollPos.y;
        g_PrimitivesToDrawNoVertexBuf[2].textureUV.y = g_PrimitivesToDrawNoVertexBuf[3].textureUV.y =
            vm->sprite->uvEnd.y + vm->uvScrollPos.y;

        this->SetAttributePointer(VERTEX_ARRAY_POSITION, sizeof(*g_PrimitivesToDrawNoVertexBuf),
                                  &g_PrimitivesToDrawNoVertexBuf[0].position);
        this->SetAttributePointer(VERTEX_ARRAY_TEX_COORD, sizeof(*g_PrimitivesToDrawNoVertexBuf),
                                  &g_PrimitivesToDrawNoVertexBuf[0].textureUV);
        this->SetAttributePointer(VERTEX_ARRAY_DIFFUSE, sizeof(*g_PrimitivesToDrawNoVertexBuf),
                                  &g_PrimitivesToDrawNoVertexBuf[0].diffuse);
        //        g_Supervisor.d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, g_PrimitivesToDrawNoVertexBuf, 0x1c);
        this->BackendDrawCall();
    }

    return ZUN_SUCCESS;
}

void AnmManager::ClearVertexBuffer()
{
    uint8_t vertex_buffer_check = (g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1;
    if (vertex_buffer_check != 0)
    {
        return;
    }
    this->spritesToDraw = 0;
    this->vertexBufferStartPtr = this->vertexBufferEndPtr = this->vertexBuffer;
}

void AnmManager::FlushVertexBuffer()
{
    if (((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1) != 0)
        return;
    if (spritesToDraw == 0)
        return;

    this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD);

    this->SetAttributePointer(VERTEX_ARRAY_POSITION, sizeof(VertexTex1Xyzrhw), &vertexBufferStartPtr->position);
    this->SetAttributePointer(VERTEX_ARRAY_TEX_COORD, sizeof(VertexTex1Xyzrhw), &vertexBufferStartPtr->textureUV);
    this->UpdateDirtyStates();

    g_GfxBackend->Draw(PRIM_TRIANGLES, 0, spritesToDraw * 6);

    this->ClearVertexBuffer();
    flushesThisFrame++;
}

/* This function copies 4 vertices creating a quad into 6 vertices
 * (2 triangles) for rendering.
 */

ZunResult AnmManager::AddSpriteToDrawBuffer(VertexTex1Xyzrhw *vertices)
{
    this->vertexBufferEndPtr[0] = vertices[0];
    this->vertexBufferEndPtr[1] = vertices[1];
    this->vertexBufferEndPtr[2] = vertices[2];
    this->vertexBufferEndPtr[3] = vertices[1];
    this->vertexBufferEndPtr[4] = vertices[2];
    this->vertexBufferEndPtr[5] = vertices[3];

    this->vertexBufferEndPtr += 6;
    this->spritesToDraw++;

    return ZUN_SUCCESS;
}

ZunResult AnmManager::DrawNoRotation(const AnmVm *vm)
{
    float fVar2;
    float fVar3;

    if (vm->flags.isVisible == 0)
    {
        return ZUN_ERROR;
    }
    if (vm->flags.flag1 == 0)
    {
        return ZUN_ERROR;
    }
    if (vm->color == 0)
    {
        return ZUN_ERROR;
    }
    fVar2 = (vm->sprite->widthPx * vm->scaleX) / 2.0f;
    fVar3 = (vm->sprite->heightPx * vm->scaleY) / 2.0f;
    if ((vm->flags.anchor & AnmVmAnchor_Left) == 0)
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x - fVar2;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x = fVar2 + vm->pos.x;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x =
            fVar2 + vm->pos.x + fVar2;
    }
    if ((vm->flags.anchor & AnmVmAnchor_Top) == 0)
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y - fVar3;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y = fVar3 + vm->pos.y;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y =
            fVar3 + vm->pos.y + fVar3;
    }
    return this->DrawOrthographic(vm, true);
}

void AnmManager::TranslateRotation(VertexTex1Xyzrhw *param_1, float x, float y, float sine, float cosine, float xOffset,
                                   float yOffset)
{
    param_1->position.x = x * cosine + y * sine + xOffset;
    param_1->position.y = -x * sine + y * cosine + yOffset;
    return;
}

ZunResult AnmManager::Draw(const AnmVm *vm)
{
    float zSine;
    float zCosine;
    float spriteXCenter;
    float spriteYCenter;
    float xOffset;
    float yOffset;
    float z;

    if (vm->rotation.z == 0.0f)
    {
        return this->DrawNoRotation(vm);
    }
    if (vm->flags.isVisible == 0)
    {
        return ZUN_ERROR;
    }
    if (vm->flags.flag1 == 0)
    {
        return ZUN_ERROR;
    }
    if (vm->color == 0)
    {
        return ZUN_ERROR;
    }
    z = vm->rotation.z;
    fsincos_wrapper(&zSine, &zCosine, z);
    xOffset = rintf(vm->pos.x);
    yOffset = rintf(vm->pos.y);
    spriteXCenter = rintf((vm->sprite->widthPx * vm->scaleX) / 2.0f);
    spriteYCenter = rintf((vm->sprite->heightPx * vm->scaleY) / 2.0f);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[0], -spriteXCenter - 0.5f, -spriteYCenter - 0.5f, zSine,
                            zCosine, xOffset, yOffset);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[1], spriteXCenter - 0.5f, -spriteYCenter - 0.5f, zSine,
                            zCosine, xOffset, yOffset);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[2], -spriteXCenter - 0.5f, spriteYCenter - 0.5f, zSine,
                            zCosine, xOffset, yOffset);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[3], spriteXCenter - 0.5f, spriteYCenter - 0.5f, zSine, zCosine,
                            xOffset, yOffset);
    g_PrimitivesToDrawVertexBuf[0].position.z = g_PrimitivesToDrawVertexBuf[1].position.z =
        g_PrimitivesToDrawVertexBuf[2].position.z = g_PrimitivesToDrawVertexBuf[3].position.z = vm->pos.z;
    if ((vm->flags.anchor & AnmVmAnchor_Left) != 0)
    {
        g_PrimitivesToDrawVertexBuf[0].position.x += spriteXCenter;
        g_PrimitivesToDrawVertexBuf[1].position.x += spriteXCenter;
        g_PrimitivesToDrawVertexBuf[2].position.x += spriteXCenter;
        g_PrimitivesToDrawVertexBuf[3].position.x += spriteXCenter;
    }
    if ((vm->flags.anchor & AnmVmAnchor_Top) != 0)
    {
        g_PrimitivesToDrawVertexBuf[0].position.y += spriteYCenter;
        g_PrimitivesToDrawVertexBuf[1].position.y += spriteYCenter;
        g_PrimitivesToDrawVertexBuf[2].position.y += spriteYCenter;
        g_PrimitivesToDrawVertexBuf[3].position.y += spriteYCenter;
    }
    return this->DrawOrthographic(vm, false);
}

ZunResult AnmManager::DrawFacingCamera(const AnmVm *vm)
{
    float centerX;
    float centerY;

    if (!vm->flags.isVisible)
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.flag1)
    {
        return ZUN_ERROR;
    }
    if (vm->color == 0)
    {
        return ZUN_ERROR;
    }

    centerX = vm->sprite->widthPx * vm->scaleX / 2.0f;
    centerY = vm->sprite->heightPx * vm->scaleY / 2.0f;
    if ((vm->flags.anchor & AnmVmAnchor_Left) == 0)
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x - centerX;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x = vm->pos.x + centerX;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x =
            vm->pos.x + centerX + centerX;
    }
    if ((vm->flags.anchor & AnmVmAnchor_Top) == 0)
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y - centerY;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y = vm->pos.y + centerY;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y =
            vm->pos.y + centerY + centerY;
    }
    return this->DrawOrthographic(vm, false);
}

ZunResult AnmManager::Draw3(const AnmVm *vm)
{
    ZunMatrix worldTransformMatrix;
    ZunMatrix rotationMatrix;
    ZunMatrix textureMatrix;
    float scaledXCenter;
    float scaledYCenter;

    if (!vm->flags.isVisible)
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.flag1)
    {
        return ZUN_ERROR;
    }
    if (vm->color == 0)
    {
        return ZUN_ERROR;
    }

    this->SetProjectionMode(PROJECTION_MODE_PERSPECTIVE);

    ZunMatrix originalView = this->dirtyTransformMatrices[MATRIX_VIEW];

    worldTransformMatrix = vm->matrix;
    worldTransformMatrix.m[0][0] *= vm->scaleX;
    worldTransformMatrix.m[1][1] *= -vm->scaleY;

    if (vm->rotation.x != 0.0)
    {
        //        D3DXMatrixRotationX(&rotationMatrix, vm->rotation.x);
        //        D3DXMatrixMultiply(&worldTransformMatrix, &worldTransformMatrix, &rotationMatrix);

        worldTransformMatrix.Rotate(vm->rotation.x, 1.0f, 0.0f, 0.0f);
    }

    if (vm->rotation.y != 0.0)
    {
        //        D3DXMatrixRotationY(&rotationMatrix, vm->rotation.y);
        //        D3DXMatrixMultiply(&worldTransformMatrix, &worldTransformMatrix, &rotationMatrix);

        worldTransformMatrix.Rotate(vm->rotation.y, 0.0f, 1.0f, 0.0f);
    }

    if (vm->rotation.z != 0.0)
    {
        //        D3DXMatrixRotationZ(&rotationMatrix, vm->rotation.z);
        //        D3DXMatrixMultiply(&worldTransformMatrix, &worldTransformMatrix, &rotationMatrix);

        worldTransformMatrix.Rotate(vm->rotation.z, 0.0f, 0.0f, 1.0f);
    }

    if ((vm->flags.anchor & AnmVmAnchor_Left) == 0)
    {
        worldTransformMatrix.m[3][0] = vm->pos.x;
    }
    else
    {
        scaledXCenter = vm->sprite->widthPx * vm->scaleX / 2.0f;
        worldTransformMatrix.m[3][0] = ZUN_FABSF(scaledXCenter) + vm->pos.x;
    }

    if ((vm->flags.anchor & AnmVmAnchor_Top) == 0)
    {
        worldTransformMatrix.m[3][1] = -vm->pos.y;
    }
    else
    {
        scaledYCenter = vm->sprite->heightPx * vm->scaleY / 2.0f;
        worldTransformMatrix.m[3][1] = -vm->pos.y - ZUN_FABSF(scaledYCenter);
    }

    worldTransformMatrix.m[3][2] = vm->pos.z;

    // Now, set transform matrix.
    ZunMatrix modelView;
    if ((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF & 1) != 0)
    {
        modelView = originalView * worldTransformMatrix;
        this->SetTransformMatrix(MATRIX_VIEW, modelView);
    }
    else
    {
        for (int i = 0; i < 4; i++)
            g_PrimitivesToDrawVertexBuf[i].position =
                ZunVec4(worldTransformMatrix * this->vertexBufferContents[i].position, 1.0f);

        g_PrimitivesToDrawVertexBuf[0].textureUV.x = g_PrimitivesToDrawVertexBuf[2].textureUV.x =
            vm->sprite->uvStart.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawVertexBuf[1].textureUV.x = g_PrimitivesToDrawVertexBuf[3].textureUV.x =
            vm->sprite->uvEnd.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawVertexBuf[0].textureUV.y = g_PrimitivesToDrawVertexBuf[1].textureUV.y =
            vm->sprite->uvStart.y + vm->uvScrollPos.y;
        g_PrimitivesToDrawVertexBuf[2].textureUV.y = g_PrimitivesToDrawVertexBuf[3].textureUV.y =
            vm->sprite->uvEnd.y + vm->uvScrollPos.y;
    }

    // Load sprite if vm->sprite is not the same as current sprite.
    if (this->currentSprite != vm->sprite)
    {
        this->currentSprite = vm->sprite;
        if ((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF & 1) != 0)
        {
            textureMatrix = vm->matrix;
            textureMatrix.m[3][0] = vm->sprite->uvStart.x + vm->uvScrollPos.x;
            textureMatrix.m[3][1] = vm->sprite->uvStart.y + vm->uvScrollPos.y;

            this->SetTransformMatrix(MATRIX_TEXTURE, textureMatrix);
        }

        this->SetCurrentTexture(this->textures[vm->sprite->sourceFileIndex].handle);
    }

    if (((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1) == 0)
    {
        this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD);
    }
    else
    {
        this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD | VERTEX_ATTR_DIFFUSE);
    }

    // Reset the render state based on the settings fo the given VM.
    this->SetRenderStateForVm(vm);

    // Draw the VM.
    if ((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF & 1) == 0)
    {

        this->AddSpriteToDrawBuffer(g_PrimitivesToDrawVertexBuf);
    }
    else
    {
        this->SetAttributePointer(VERTEX_ARRAY_POSITION, sizeof(*g_PrimitivesToDrawUnknown),
                                  &g_PrimitivesToDrawUnknown[0].position);
        this->SetAttributePointer(VERTEX_ARRAY_TEX_COORD, sizeof(*g_PrimitivesToDrawUnknown),
                                  &g_PrimitivesToDrawUnknown[0].textureUV);
        this->SetAttributePointer(VERTEX_ARRAY_DIFFUSE, sizeof(*g_PrimitivesToDrawUnknown),
                                  &g_PrimitivesToDrawUnknown[0].diffuse);

        this->BackendDrawCall();
        this->SetTransformMatrix(MATRIX_VIEW, originalView);
    }

    return ZUN_SUCCESS;
}

ZunResult AnmManager::Draw2(const AnmVm *vm)
{
    ZunMatrix worldTransformMatrix;
    ZunMatrix unusedMatrix;
    ZunMatrix textureMatrix;

    if (!vm->flags.isVisible)
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.flag1)
    {
        return ZUN_ERROR;
    }

    if (vm->rotation.x != 0 || vm->rotation.y != 0 || vm->rotation.z != 0)
    {
        return this->Draw3(vm);
    }

    if (vm->color == 0)
    {
        return ZUN_ERROR;
    }

    SetProjectionMode(PROJECTION_MODE_PERSPECTIVE);

    worldTransformMatrix = vm->matrix;
    worldTransformMatrix.m[3][0] = rintf(vm->pos.x) - 0.5f;
    worldTransformMatrix.m[3][1] = -rintf(vm->pos.y) + 0.5f;
    if ((vm->flags.anchor & AnmVmAnchor_Left) != 0)
    {
        worldTransformMatrix.m[3][0] += (vm->sprite->widthPx * vm->scaleX) / 2.0f;
    }
    if ((vm->flags.anchor & AnmVmAnchor_Top) != 0)
    {
        worldTransformMatrix.m[3][1] -= (vm->sprite->heightPx * vm->scaleY) / 2.0f;
    }
    worldTransformMatrix.m[3][2] = vm->pos.z;
    worldTransformMatrix.m[0][0] *= vm->scaleX;
    worldTransformMatrix.m[1][1] *= -vm->scaleY;

    ZunMatrix originalView = this->dirtyTransformMatrices[MATRIX_VIEW];
    ZunMatrix modelView;

    if ((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF & 1) != 0)
    {
        modelView = originalView * worldTransformMatrix;
        this->SetTransformMatrix(MATRIX_VIEW, modelView);
    }
    else
    {
        for (int i = 0; i < 4; i++)
            g_PrimitivesToDrawVertexBuf[i].position =
                ZunVec4(worldTransformMatrix * this->vertexBufferContents[i].position, 1.0f);

        g_PrimitivesToDrawVertexBuf[0].textureUV.x = g_PrimitivesToDrawVertexBuf[2].textureUV.x =
            vm->sprite->uvStart.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawVertexBuf[1].textureUV.x = g_PrimitivesToDrawVertexBuf[3].textureUV.x =
            vm->sprite->uvEnd.x + vm->uvScrollPos.x;
        g_PrimitivesToDrawVertexBuf[0].textureUV.y = g_PrimitivesToDrawVertexBuf[1].textureUV.y =
            vm->sprite->uvStart.y + vm->uvScrollPos.y;
        g_PrimitivesToDrawVertexBuf[2].textureUV.y = g_PrimitivesToDrawVertexBuf[3].textureUV.y =
            vm->sprite->uvEnd.y + vm->uvScrollPos.y;
    }
    if (this->currentSprite != vm->sprite)
    {
        this->currentSprite = vm->sprite;
        if ((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF & 1) != 0)
        {
            textureMatrix = vm->matrix;
            textureMatrix.m[3][0] = vm->sprite->uvStart.x + vm->uvScrollPos.x;
            textureMatrix.m[3][1] = vm->sprite->uvStart.y + vm->uvScrollPos.y;

            this->SetTransformMatrix(MATRIX_TEXTURE, textureMatrix);
        }

        //        if (this->currentTextureHandle != this->textures[vm->sprite->sourceFileIndex].handle)
        //        {
        //            this->currentTexture = this->textures[vm->sprite->sourceFileIndex];
        //            g_Supervisor.d3dDevice->SetTexture(0, this->currentTexture);
        //        }

        this->SetCurrentTexture(this->textures[vm->sprite->sourceFileIndex].handle);

        if (((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF) & 1) == 0)
        {
            this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD);
        }
        else
        {
            this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD | VERTEX_ATTR_DIFFUSE);
        }
    }

    this->SetRenderStateForVm(vm);

    if ((g_Supervisor.cfg.opts >> GCOS_DONT_USE_VERTEX_BUF & 1) == 0)
    {
        this->AddSpriteToDrawBuffer(g_PrimitivesToDrawVertexBuf);
    }
    else
    {
        this->SetAttributePointer(VERTEX_ARRAY_POSITION, sizeof(*g_PrimitivesToDrawUnknown),
                                  &g_PrimitivesToDrawUnknown[0].position);
        this->SetAttributePointer(VERTEX_ARRAY_TEX_COORD, sizeof(*g_PrimitivesToDrawUnknown),
                                  &g_PrimitivesToDrawUnknown[0].textureUV);
        this->SetAttributePointer(VERTEX_ARRAY_DIFFUSE, sizeof(*g_PrimitivesToDrawUnknown),
                                  &g_PrimitivesToDrawUnknown[0].diffuse);

        //        g_Supervisor.d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, , 0x18);

        this->BackendDrawCall();

        this->SetTransformMatrix(MATRIX_VIEW, originalView);
    }

    return ZUN_SUCCESS;
}

#define AnmF32Arg(index) (*(LE<float> *)&curInstr->args[index])
#define AnmI32Arg(index) (*(LE<int32_t> *)&curInstr->args[index])
#define AnmU32Arg(index) (*(LE<uint32_t> *)&curInstr->args[index])
#define AnmI16Arg(index) (*(LE<int16_t> *)&curInstr->args[index])

int32_t AnmManager::ExecuteScript(AnmVm *vm)
{
    const AnmRawInstr *curInstr;
    const AnmRawInstr *nextInstr;
    ZunColor local_28;
    ZunColor local_2c;
    float local_30;
    int32_t local_34;
    int32_t local_38;
    float local_3c;

    if (vm->currentInstruction == NULL)
    {
        return 1;
    }

    if (vm->pendingInterrupt != 0)
    {
        goto yolo;
    }

    while (curInstr = vm->currentInstruction, curInstr->time <= vm->currentTimeInScript.AsFrames())
    {
        switch (curInstr->opcode)
        {
        case AnmOpcode_Exit:
            vm->flags.isVisible = 0;
        case AnmOpcode_ExitHide:
            vm->currentInstruction = NULL;
            return 1;
        case AnmOpcode_SetActiveSprite:
            vm->flags.isVisible = 1;
            this->SetActiveSprite(vm, AnmI32Arg(0) + this->spriteIndices[vm->anmFileIndex]);
            vm->timeOfLastSpriteSet = vm->currentTimeInScript.AsFrames();
            break;
        case AnmOpcode_SetRandomSprite:
            vm->flags.isVisible = 1;
            this->SetActiveSprite(vm, AnmI32Arg(0) + g_Rng.GetRandomU16InRange(AnmI32Arg(1)) +
                                          this->spriteIndices[vm->anmFileIndex]);
            vm->timeOfLastSpriteSet = vm->currentTimeInScript.AsFrames();
            break;
        case AnmOpcode_SetScale:
            vm->scaleX = AnmF32Arg(0);
            vm->scaleY = AnmF32Arg(1);
            break;
        case AnmOpcode_SetAlpha:
            TH06_COLOR_SET_COMPONENT(vm->color, TH06_COLOR_ALPHA_BYTE_IDX, AnmI32Arg(0) & 0xff);
            break;
        case AnmOpcode_SetColor:
            vm->color = TH06_COLOR_COMBINE_ALPHA(AnmI32Arg(0), vm->color);
            break;
        case AnmOpcode_Jump:
            vm->currentInstruction = (AnmRawInstr *)(((uint8_t *)vm->beginingOfScript->args) + AnmI32Arg(0) - 4);
            vm->currentTimeInScript.current = vm->currentInstruction->time;
            continue;
        case AnmOpcode_FlipX:
            vm->flags.flip ^= 1;
            vm->scaleX *= -1.f;
            break;
        case AnmOpcode_UsePosOffset:
            vm->flags.usePosOffset = AnmI32Arg(0);
            break;
        case AnmOpcode_FlipY:
            vm->flags.flip ^= 2;
            vm->scaleY *= -1.f;
            break;
        case AnmOpcode_SetRotation:
            vm->rotation.x = AnmF32Arg(0);
            vm->rotation.y = AnmF32Arg(1);
            vm->rotation.z = AnmF32Arg(2);
            break;
        case AnmOpcode_SetAngleVel:
            vm->angleVel.x = AnmF32Arg(0);
            vm->angleVel.y = AnmF32Arg(1);
            vm->angleVel.z = AnmF32Arg(2);
            break;
        case AnmOpcode_SetScaleSpeed:
            vm->scaleInterpFinalX = AnmF32Arg(0);
            vm->scaleInterpFinalY = AnmF32Arg(1);
            vm->scaleInterpEndTime = 0;
            break;
        case AnmOpcode_ScaleTime:
            vm->scaleInterpFinalX = AnmF32Arg(0);
            vm->scaleInterpFinalY = AnmF32Arg(1);

            vm->scaleInterpEndTime = AnmI16Arg(2);
            vm->scaleInterpTime.InitializeForPopup();

            vm->scaleInterpInitialX = vm->scaleX;
            vm->scaleInterpInitialY = vm->scaleY;
            break;
        case AnmOpcode_Fade:
            vm->alphaInterpInitial = vm->color;
            vm->alphaInterpFinal = TH06_COLOR_SET_ALPHA2(vm->color, AnmU32Arg(0));
            vm->alphaInterpEndTime = AnmU32Arg(1);
            vm->alphaInterpTime.InitializeForPopup();
            break;
        case AnmOpcode_SetBlendAdditive:
            vm->flags.blendMode = AnmVmBlendMode_One;
            break;
        case AnmOpcode_SetBlendDefault:
            vm->flags.blendMode = AnmVmBlendMode_InvSrcAlpha;
            break;
        case AnmOpcode_SetPosition:
            if (vm->flags.usePosOffset == 0)
            {
                vm->pos = ZunVec3(AnmF32Arg(0), AnmF32Arg(1), AnmF32Arg(2));
            }
            else
            {
                vm->posOffset = ZunVec3(AnmF32Arg(0), AnmF32Arg(1), AnmF32Arg(2));
            }
            break;
        case AnmOpcode_PosTimeAccel:
            vm->flags.posTime = 2;
            goto PosTimeDoStuff;
        case AnmOpcode_PosTimeDecel:
            vm->flags.posTime = 1;
            goto PosTimeDoStuff;
        case AnmOpcode_PosTimeLinear:
            vm->flags.posTime = 0;
        PosTimeDoStuff:
            if (vm->flags.usePosOffset == 0)
            {
                // This was supposedly originally a memcpy, but any sane 
                // compiler should compile a struct assignment to a memcpy
                vm->posInterpInitial = vm->pos;
            }
            else
            {
                // This was supposedly originally a memcpy, but any sane 
                // compiler should compile a struct assignment to a memcpy
                vm->posInterpInitial = vm->posOffset;
            }
            vm->posInterpFinal = ZunVec3(AnmF32Arg(0), AnmF32Arg(1), AnmF32Arg(2));
            vm->posInterpEndTime = AnmI32Arg(3);
            vm->posInterpTime.InitializeForPopup();
            break;
        case AnmOpcode_StopHide:
            vm->flags.isVisible = 0;
        case AnmOpcode_Stop:
            if (vm->pendingInterrupt == 0)
            {
                vm->flags.isStopped = 1;
                vm->currentTimeInScript.Decrement(1);
                goto stop;
            }
        yolo:
            nextInstr = NULL;
            curInstr = vm->beginingOfScript;
            while ((curInstr->opcode != AnmOpcode_InterruptLabel || vm->pendingInterrupt != AnmI32Arg(0)) &&
                   curInstr->opcode != AnmOpcode_Exit && curInstr->opcode != AnmOpcode_ExitHide)
            {
                if (curInstr->opcode == AnmOpcode_InterruptLabel && AnmI32Arg(0) == -1)
                {
                    nextInstr = curInstr;
                }
                curInstr = (AnmRawInstr *)(((uint8_t *)curInstr->args) + curInstr->argsCount);
            }

            vm->pendingInterrupt = 0;
            vm->flags.isStopped = 0;
            if (curInstr->opcode != AnmOpcode_InterruptLabel)
            {
                if (nextInstr == NULL)
                {
                    vm->currentTimeInScript.Decrement(1);
                    goto stop;
                }
                curInstr = nextInstr;
            }

            curInstr = (AnmRawInstr *)(((uint8_t *)curInstr->args) + curInstr->argsCount);
            vm->currentInstruction = curInstr;
            vm->currentTimeInScript.SetCurrent(vm->currentInstruction->time);
            vm->flags.isVisible = 1;
            continue;
        case AnmOpcode_SetVisibility:
            vm->flags.isVisible = AnmI32Arg(0);
            break;
        case AnmOpcode_AnchorTopLeft:
            vm->flags.anchor = AnmVmAnchor_TopLeft;
            break;
        case AnmOpcode_SetAutoRotate:
            vm->autoRotate = AnmI32Arg(0);
            break;
        case AnmOpcode_UVScrollX:
            vm->uvScrollPos.x += AnmF32Arg(0);
            if (vm->uvScrollPos.x >= 1.0f)
            {
                vm->uvScrollPos.x -= 1.0f;
            }
            else if (vm->uvScrollPos.x < 0.0f)
            {
                vm->uvScrollPos.x += 1.0f;
            }
            break;
        case AnmOpcode_UVScrollY:
            vm->uvScrollPos.y += AnmF32Arg(0);
            if (vm->uvScrollPos.y >= 1.0f)
            {
                vm->uvScrollPos.y -= 1.0f;
            }
            else if (vm->uvScrollPos.y < 0.0f)
            {
                vm->uvScrollPos.y += 1.0f;
            }
            break;
        case AnmOpcode_SetZWriteDisable:
            vm->flags.zWriteDisable = AnmI32Arg(0);
            break;
        case AnmOpcode_Nop:
        case AnmOpcode_InterruptLabel:
        default:
            break;
        }
        vm->currentInstruction = (AnmRawInstr *)(((uint8_t *)curInstr->args) + curInstr->argsCount);
    }

stop:
    if (vm->angleVel.x != 0.0f)
    {
        vm->rotation.x =
            utils::AddNormalizeAngle(vm->rotation.x, g_Supervisor.effectiveFramerateMultiplier * vm->angleVel.x);
    }
    if (vm->angleVel.y != 0.0f)
    {
        vm->rotation.y =
            utils::AddNormalizeAngle(vm->rotation.y, g_Supervisor.effectiveFramerateMultiplier * vm->angleVel.y);
    }
    if (vm->angleVel.z != 0.0f)
    {
        vm->rotation.z =
            utils::AddNormalizeAngle(vm->rotation.z, g_Supervisor.effectiveFramerateMultiplier * vm->angleVel.z);
    }
    if (vm->scaleInterpEndTime > 0)
    {
        vm->scaleInterpTime.Tick();
        if (vm->scaleInterpTime.AsFrames() >= vm->scaleInterpEndTime)
        {
            vm->scaleY = vm->scaleInterpFinalY;
            vm->scaleX = vm->scaleInterpFinalX;
            vm->scaleInterpEndTime = 0;
            vm->scaleInterpFinalY = 0.0;
            vm->scaleInterpFinalX = 0.0;
        }
        else
        {
            vm->scaleX = (vm->scaleInterpFinalX - vm->scaleInterpInitialX) * vm->scaleInterpTime.AsFramesFloat() /
                             vm->scaleInterpEndTime +
                         vm->scaleInterpInitialX;
            vm->scaleY = (vm->scaleInterpFinalY - vm->scaleInterpInitialY) * vm->scaleInterpTime.AsFramesFloat() /
                             vm->scaleInterpEndTime +
                         vm->scaleInterpInitialY;
        }
        if ((vm->flags.flip & 1) != 0)
        {
            vm->scaleX = vm->scaleX * -1.f;
        }
        if ((vm->flags.flip & 2) != 0)
        {
            vm->scaleY = vm->scaleY * -1.f;
        }
    }
    else
    {
        vm->scaleY = g_Supervisor.effectiveFramerateMultiplier * vm->scaleInterpFinalY + vm->scaleY;
        vm->scaleX = g_Supervisor.effectiveFramerateMultiplier * vm->scaleInterpFinalX + vm->scaleX;
    }
    if (0 < vm->alphaInterpEndTime)
    {
        vm->alphaInterpTime.Tick();
        local_2c = vm->alphaInterpInitial;
        local_28 = vm->alphaInterpFinal;
        local_30 = vm->alphaInterpTime.AsFramesFloat() / (float)vm->alphaInterpEndTime;
        if (local_30 >= 1.0f)
        {
            local_30 = 1.0;
        }
        for (local_38 = 0; local_38 < 4; local_38++)
        {
            local_34 = ((float)TH06_COLOR_GET_COMPONENT(local_28, local_38) - (float)TH06_COLOR_GET_COMPONENT(local_2c, local_38)) *
                           local_30 +
                       TH06_COLOR_GET_COMPONENT(local_2c, local_38);
            if (local_34 < 0)
            {
                local_34 = 0;
            }
            TH06_COLOR_SET_COMPONENT(local_2c, local_38, local_34 >= 256 ? 255 : local_34);
        }
        vm->color = local_2c;
        if (vm->alphaInterpTime.AsFrames() >= vm->alphaInterpEndTime)
        {
            vm->alphaInterpEndTime = 0;
        }
    }
    if (vm->posInterpEndTime != 0)
    {
        local_3c = vm->posInterpTime.AsFramesFloat() / (float)vm->posInterpEndTime;
        if (local_3c >= 1.0f)
        {
            local_3c = 1.0;
        }
        switch (vm->flags.posTime)
        {
        case 1:
            local_3c = 1.0f - local_3c;
            local_3c *= local_3c;
            local_3c = 1.0f - local_3c;
            break;
        case 2:
            local_3c = 1.0f - local_3c;
            local_3c = local_3c * local_3c * local_3c * local_3c;
            local_3c = 1.0f - local_3c;
            break;
        }
        if (vm->flags.usePosOffset == 0)
        {
            vm->pos.x = local_3c * vm->posInterpFinal.x + (1.0f - local_3c) * vm->posInterpInitial.x;
            vm->pos.y = local_3c * vm->posInterpFinal.y + (1.0f - local_3c) * vm->posInterpInitial.y;
            vm->pos.z = local_3c * vm->posInterpFinal.z + (1.0f - local_3c) * vm->posInterpInitial.z;
        }
        else
        {
            vm->posOffset.x = local_3c * vm->posInterpFinal.x + (1.0f - local_3c) * vm->posInterpInitial.x;
            vm->posOffset.y = local_3c * vm->posInterpFinal.y + (1.0f - local_3c) * vm->posInterpInitial.y;
            vm->posOffset.z = local_3c * vm->posInterpFinal.z + (1.0f - local_3c) * vm->posInterpInitial.z;
        }

        if (vm->posInterpTime.AsFrames() >= vm->posInterpEndTime)
        {
            vm->posInterpEndTime = 0;
        }
        vm->posInterpTime.Tick();
    }
    vm->currentTimeInScript.Tick();
    return 0;
}

#undef AnmI32Arg
#undef AnmF32Arg
#undef AnmU32Arg
#undef AnmI16Arg

void AnmManager::DrawTextToSprite(uint32_t textureDstIdx, int32_t xPos, int32_t yPos, int32_t spriteWidth, int32_t spriteHeight,
                                  int32_t fontWidth, int32_t fontHeight, ZunColor textColor, ZunColor shadowColor,
                                  const char *strToPrint)
{
    if (fontWidth <= 0)
    {
        fontWidth = 15;
    }
    if (fontHeight <= 0)
    {
        fontHeight = 15;
    }

    TextHelper::RenderTextToTexture(xPos, yPos, spriteWidth, spriteHeight, fontWidth, fontHeight, textColor,
                                    shadowColor, strToPrint, &this->textures[textureDstIdx]);
    //
    //    this->SetCurrentTexture(this->textures[textureDstIdx].handle);
    //    g_glFuncTable.glTexImage2D(GL_TEXTURE_2D, 0, g_TextureFormatGLFormatMapping[]);

    return;
}

void AnmManager::DrawVmTextFmt(AnmVm *vm, ZunColor textColor, ZunColor shadowColor, const char *fmt, ...)
{
    uint32_t fontWidth;
    char buffer[64];
    va_list argptr;

    fontWidth = vm->fontWidth;
    va_start(argptr, fmt);
    vsprintf(buffer, fmt, argptr);
    va_end(argptr);
    this->DrawTextToSprite(vm->sprite->sourceFileIndex, vm->sprite->startPixelInclusive.x,
                           vm->sprite->startPixelInclusive.y, vm->sprite->textureWidth, vm->sprite->textureHeight,
                           fontWidth, vm->fontHeight, textColor, shadowColor, buffer);
    vm->flags.isVisible = true;
    return;
}

void AnmManager::DrawStringFormat(AnmVm *vm, ZunColor textColor, ZunColor shadowColor, const char *fmt, ...)
{
    char buf[64];
    va_list args;
    int32_t fontWidth;
    int32_t secondPartStartX;

    fontWidth = vm->fontWidth <= 0 ? 15 : vm->fontWidth;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    this->DrawTextToSprite(vm->sprite->sourceFileIndex, vm->sprite->startPixelInclusive.x,
                           vm->sprite->startPixelInclusive.y, vm->sprite->textureWidth, vm->sprite->textureHeight,
                           fontWidth, vm->fontHeight, textColor, shadowColor, " ");
    secondPartStartX =
        vm->sprite->startPixelInclusive.x + vm->sprite->textureWidth - ((float)strlen(buf) * (float)(fontWidth + 1) / 2.0f);
    this->DrawTextToSprite(vm->sprite->sourceFileIndex, secondPartStartX, vm->sprite->startPixelInclusive.y,
                           vm->sprite->textureWidth, vm->sprite->textureHeight, fontWidth, vm->fontHeight, textColor,
                           shadowColor, buf);
    vm->flags.isVisible = true;
    return;
}

void AnmManager::DrawStringFormat2(AnmVm *vm, ZunColor textColor, ZunColor shadowColor, const char *fmt, ...)
{
    char buf[64];
    va_list args;
    int32_t fontWidth;
    int32_t secondPartStartX;

    fontWidth = vm->fontWidth <= 0 ? 15 : vm->fontWidth;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    this->DrawTextToSprite(vm->sprite->sourceFileIndex, vm->sprite->startPixelInclusive.x,
                           vm->sprite->startPixelInclusive.y, vm->sprite->textureWidth, vm->sprite->textureHeight,
                           fontWidth, vm->fontHeight, textColor, shadowColor, " ");
    secondPartStartX = vm->sprite->startPixelInclusive.x + vm->sprite->textureWidth / 2.0f -
                       ((float)strlen(buf) * (float)(fontWidth + 1) / 4.0f);
    this->DrawTextToSprite(vm->sprite->sourceFileIndex, secondPartStartX, vm->sprite->startPixelInclusive.y,
                           vm->sprite->textureWidth, vm->sprite->textureHeight, fontWidth, vm->fontHeight, textColor,
                           shadowColor, buf);
    vm->flags.isVisible = true;
    return;
}

void AnmManager::CopySurfaceToBackBuffer(int32_t surfaceIdx, int32_t srcX, int32_t srcY, int32_t dstX, int32_t dstY)
{
    if (surfaceIdx < 0 || surfaceIdx >= ARRAY_SIZE_SIGNED(this->surfaces))
    {
        return;
    }

    Surface *srcSurface = this->surfaces[surfaceIdx];
    if (srcSurface == NULL)
    {
        return;
    }

    if (srcX < 0 || srcY < 0 || (uint32_t)srcX >= srcSurface->width || (uint32_t)srcY >= srcSurface->height)
    {
        return;
    }

    CopySurfaceRectToBackBuffer(surfaceIdx, dstX, dstY, srcX, srcY,
                                (int32_t)srcSurface->width - srcX, (int32_t)srcSurface->height - srcY);
}

void AnmManager::CopySurfaceRectToBackBuffer(int32_t surfaceIdx, int32_t rectX, int32_t rectY, int32_t rectLeft,
                                             int32_t rectTop, int32_t width, int32_t height)
{
    if (surfaceIdx < 0 || surfaceIdx >= ARRAY_SIZE_SIGNED(this->surfaces))
    {
        return;
    }

    Surface *srcSurface = this->surfaces[surfaceIdx];
    if (srcSurface == NULL || srcSurface->pixels == NULL || width <= 0 || height <= 0)
    {
        return;
    }

    if (rectLeft < 0 || rectTop < 0 || rectLeft + width > (int32_t)srcSurface->width ||
        rectTop + height > (int32_t)srcSurface->height)
    {
        return;
    }

    Rect srcRect = {rectLeft, rectTop, width, height};
    Rect dstRect = {rectX, rectY, width, height};
    ApplySurfaceToColorBuffer(srcSurface, srcRect, dstRect);
}

void AnmManager::ApplySurfaceToColorBuffer(Surface *src, const Rect &srcRect, const Rect &dstRect)
{
    ZunViewport originalViewport;
    ZunViewport fullscreenViewport;

    if (g_GfxBackend == NULL || src == NULL || src->pixels == NULL)
    {
        return;
    }

    if (srcRect.w <= 0 || srcRect.h <= 0 || dstRect.w <= 0 || dstRect.h <= 0)
    {
        return;
    }

    if (srcRect.x < 0 || srcRect.y < 0 || srcRect.x + srcRect.w > (int32_t)src->width ||
        srcRect.y + srcRect.h > (int32_t)src->height)
    {
        return;
    }

    if (src->bytesPerPixel != 3 && src->bytesPerPixel != 4)
    {
        return;
    }

    uint8_t *surfaceData = ExtractSurfacePixels(src, src->bytesPerPixel);
    if (surfaceData == NULL)
    {
        return;
    }

    originalViewport.Get();

    fullscreenViewport.x = 0;
    fullscreenViewport.y = 0;
    fullscreenViewport.height = GAME_WINDOW_HEIGHT;
    fullscreenViewport.width = GAME_WINDOW_WIDTH;
    fullscreenViewport.minZ = 0.0f;
    fullscreenViewport.maxZ = 1.0f;

    fullscreenViewport.Set();

    this->SetProjectionMode(PROJECTION_MODE_ORTHOGRAPHIC);

    CreateTextureObject();

    uint32_t textureWidth = src->width;
    uint32_t textureHeight = src->height;
    PixelFormat pixelFormat = src->bytesPerPixel == 4 ? PIXEL_RGBA : PIXEL_RGB;

    g_GfxBackend->SetTextureImage(textureWidth, textureHeight, pixelFormat, PIXEL_UNSIGNED_BYTE, surfaceData);
    delete[] surfaceData;

    VertexTex1DiffuseXyz verts[4];

    verts[0].position = ZunVec3((float)dstRect.x, (float)dstRect.y, 0.0f);
    verts[1].position = ZunVec3((float)(dstRect.x + dstRect.w), (float)dstRect.y, 0.0f);
    verts[2].position = ZunVec3((float)dstRect.x, (float)(dstRect.y + dstRect.h), 0.0f);
    verts[3].position = ZunVec3((float)(dstRect.x + dstRect.w), (float)(dstRect.y + dstRect.h), 0.0f);

    verts[0].textureUV = ZunVec2((float)srcRect.x / textureWidth, (float)srcRect.y / textureHeight);
    verts[1].textureUV = ZunVec2((float)(srcRect.x + srcRect.w) / textureWidth, (float)srcRect.y / textureHeight);
    verts[2].textureUV = ZunVec2((float)srcRect.x / textureWidth, (float)(srcRect.y + srcRect.h) / textureHeight);
    verts[3].textureUV = ZunVec2((float)(srcRect.x + srcRect.w) / textureWidth,
                                 (float)(srcRect.y + srcRect.h) / textureHeight);

    this->SetVertexAttributes(VERTEX_ATTR_TEX_COORD);

    this->SetAttributePointer(VERTEX_ARRAY_POSITION, sizeof(*verts), &verts[0].position);
    this->SetAttributePointer(VERTEX_ARRAY_TEX_COORD, sizeof(*verts), &verts[0].textureUV);

    this->SetColorOp(COMPONENT_ALPHA, COLOR_OP_REPLACE);
    this->SetColorOp(COMPONENT_RGB, COLOR_OP_REPLACE);

    this->SetDepthMask(false);
    this->SetDepthFunc(DEPTH_FUNC_ALWAYS);

    this->BackendDrawCall();

    this->SetColorOp(COMPONENT_ALPHA, COLOR_OP_MODULATE);
    this->SetColorOp(COMPONENT_RGB, COLOR_OP_MODULATE);

    g_GfxBackend->DeleteTexture(this->currentTextureHandle);

    this->SetCurrentSprite(NULL);
    this->SetCurrentTexture(0);
    this->SetCurrentBlendMode(0xff);

    originalViewport.Set();
}
