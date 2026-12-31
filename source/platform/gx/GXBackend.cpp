#include "GXBackend.hpp"
#include "AnmManager.hpp"
#include "graphics/GfxInterface.hpp"
#include "ogc/gx.h"
#include "platform.h"
#include <gccore.h>
#include <malloc.h>
#include <ogc/cache.h>
#include <cmath>
#include <cstdlib>
#include <cstring>


#define GX_MAX_TEXTURES 512u
/* Textures larger than 256x256 use compact 16-bit GX formats to conserve RAM. */
#define GX_LARGE_TEXTURE_PIXELS (256u * 256u)

struct GXTextureSlot
{
    GXTexObj obj;
    void *gxData;
    uint32_t width;
    uint32_t height;
    PixelFormat sourceFormat;
    PixelDataType sourceType;
    uint32_t gxFormat;
    bool allocated;
    bool valid;
};

static GXTextureSlot s_textures[GX_MAX_TEXTURES];
static uint32_t s_boundTexture = 0;
static bool s_clearAfterPresent = false;

static GXColor ZunColorToGXColor(ZunColor color)
{
    GXColor result;
    result.r = (uint8_t)((color >> 16) & 0xFF);
    result.g = (uint8_t)((color >> 8) & 0xFF);
    result.b = (uint8_t)(color & 0xFF);
    result.a = (uint8_t)((color >> 24) & 0xFF);
    return result;
}

static uint32_t ChooseGXFormat(uint32_t width, uint32_t height, PixelFormat fmt, PixelDataType type)
{
    const uint64_t pixels = (uint64_t)width * height;
    const bool large = pixels > GX_LARGE_TEXTURE_PIXELS;

    if (type == PIXEL_UNSIGNED_BYTE)
    {
        if (fmt == PIXEL_RGBA)
        {
            return GX_TF_RGBA8;
        }
        return large ? GX_TF_RGB565 : GX_TF_RGBA8;
    }

    if (type == PIXEL_UNSIGNED_SHORT_5_6_5)
    {
        return GX_TF_RGB565;
    }

    return large ? GX_TF_RGB5A3 : GX_TF_RGBA8;
}

static void ReadTexturePixel(const uint8_t *src, PixelFormat fmt, PixelDataType type, uint8_t *r, uint8_t *g,
                             uint8_t *b, uint8_t *a)
{
    *r = 0;
    *g = 0;
    *b = 0;
    *a = 0xFF;

    if (type == PIXEL_UNSIGNED_BYTE)
    {
        *r = src[0];
        *g = src[1];
        *b = src[2];
        if (fmt == PIXEL_RGBA)
        {
            *a = src[3];
        }
        return;
    }

    uint16_t value;
    std::memcpy(&value, src, sizeof(value));

    if (type == PIXEL_UNSIGNED_SHORT_5_5_5_1)
    {
        *r = (uint8_t)(((value >> 11) & 31) * 255 / 31);
        *g = (uint8_t)(((value >> 6) & 31) * 255 / 31);
        *b = (uint8_t)(((value >> 1) & 31) * 255 / 31);
        *a = (value & 1) ? 255 : 0;
    }
    else if (type == PIXEL_UNSIGNED_SHORT_5_6_5)
    {
        *r = (uint8_t)(((value >> 11) & 31) * 255 / 31);
        *g = (uint8_t)(((value >> 5) & 63) * 255 / 63);
        *b = (uint8_t)((value & 31) * 255 / 31);
    }
    else
    {
        *r = (uint8_t)(((value >> 12) & 15) * 17);
        *g = (uint8_t)(((value >> 8) & 15) * 17);
        *b = (uint8_t)(((value >> 4) & 15) * 17);
        *a = (uint8_t)((value & 15) * 17);
    }
}

static uint32_t SourceBytesPerPixel(PixelFormat fmt, PixelDataType type)
{
    if (type != PIXEL_UNSIGNED_BYTE)
    {
        return 2;
    }
    return fmt == PIXEL_RGBA ? 4 : 3;
}

static void WriteGXPixel(uint8_t *dst, uint32_t tileIndex, uint32_t pixelIndex, uint32_t gxFormat, uint8_t r,
                         uint8_t g, uint8_t b, uint8_t a)
{
    if (gxFormat == GX_TF_RGBA8)
    {
        uint8_t *tile = dst + (size_t)tileIndex * 64;
        tile[pixelIndex * 2] = a;
        tile[pixelIndex * 2 + 1] = r;
        tile[32 + pixelIndex * 2] = g;
        tile[32 + pixelIndex * 2 + 1] = b;
    }
    else if (gxFormat == GX_TF_RGB565)
    {
        uint16_t value = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        std::memcpy(dst + (size_t)tileIndex * 32 + pixelIndex * 2, &value, sizeof(value));
    }
    else
    {
        uint16_t value;
        if (a == 0xFF)
        {
            value = (uint16_t)(0x8000 | ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
        }
        else
        {
            value = (uint16_t)(((a * 7 + 127) / 255) << 12 | ((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4));
        }
        std::memcpy(dst + (size_t)tileIndex * 32 + pixelIndex * 2, &value, sizeof(value));
    }
}

static bool UploadTiledTexture(GXTextureSlot *slot, uint32_t width, uint32_t height, PixelFormat fmt,
                               PixelDataType type, const void *data)
{
    const uint32_t gxFormat = ChooseGXFormat(width, height, fmt, type);
    const uint32_t texSize = GX_GetTexBufferSize((uint16_t)width, (uint16_t)height, gxFormat, GX_FALSE, 0);
    const uint32_t allocSize = (texSize + 31u) & ~31u;

    if (slot->gxData != NULL)
    {
        std::free(slot->gxData);
        slot->gxData = NULL;
    }

    slot->gxData = memalign(32, allocSize);
    if (slot->gxData == NULL)
    {
        return false;
    }

    std::memset(slot->gxData, 0, allocSize);
    uint8_t *dst = (uint8_t *)slot->gxData;

    if (data != NULL)
    {
        const uint8_t *src = (const uint8_t *)data;
        const uint32_t srcBytesPerPixel = SourceBytesPerPixel(fmt, type);
        const uint32_t tilesPerRow = (width + 3u) / 4u;

        for (uint32_t by = 0; by < height; by += 4u)
        {
            for (uint32_t bx = 0; bx < width; bx += 4u)
            {
                const uint32_t tileIndex = (by / 4u) * tilesPerRow + (bx / 4u);

                for (uint32_t ty = 0; ty < 4u; ty++)
                {
                    for (uint32_t tx = 0; tx < 4u; tx++)
                    {
                        const uint32_t x = bx + tx;
                        const uint32_t y = by + ty;
                        const uint32_t pixelIndex = ty * 4u + tx;
                        uint8_t r = 0;
                        uint8_t g = 0;
                        uint8_t b = 0;
                        uint8_t a = 0;

                        if (x < width && y < height)
                        {
                            /* Convert top-down image rows to GX's bottom-up texture layout. */
                            const uint32_t srcY = height - 1u - y;
                            const uint8_t *pixel = src + ((size_t)srcY * width + x) * srcBytesPerPixel;
                            ReadTexturePixel(pixel, fmt, type, &r, &g, &b, &a);
                        }

                        WriteGXPixel(dst, tileIndex, pixelIndex, gxFormat, r, g, b, a);
                    }
                }
            }
        }
    }
    else if (width == 1 && height == 1)
    {
        std::memset(dst, 0xFF, allocSize);
    }

    DCFlushRange(slot->gxData, allocSize);
    GX_InitTexObj(&slot->obj, slot->gxData, (uint16_t)width, (uint16_t)height, gxFormat, GX_CLAMP, GX_CLAMP,
                  GX_FALSE);
    GX_InitTexObjFilterMode(&slot->obj, GX_LINEAR, GX_LINEAR);
    slot->width = width;
    slot->height = height;
    slot->sourceFormat = fmt;
    slot->sourceType = type;
    slot->gxFormat = gxFormat;
    slot->valid = true;
    return true;
}

GfxInterface *GXBackend::Init()
{
    std::memset(s_textures, 0, sizeof(s_textures));
    s_boundTexture = 0;
    s_clearAfterPresent = false;

    GXColor clearColor = {0, 0, 0, 0xff};
    GX_SetCopyClear(clearColor, GX_MAX_Z24);
    GX_SetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    GX_SetCullMode(GX_CULL_NONE);

    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);

    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);

    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);

    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    {
        Mtx identity;
        guMtxIdentity(identity);
        GX_LoadTexMtxImm(identity, GX_TEXMTX0, GX_MTX3x4);
    }

    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GX_SetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GX_SetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);

    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetAlphaUpdate(GX_TRUE);
    GX_SetAlphaCompare(GX_GEQUAL, 4, GX_AOP_AND, GX_ALWAYS, 0);

    GXBackend *backend = new GXBackend();
    backend->modelMatrix.Identity();
    backend->viewMatrix.Identity();
    backend->projMatrix.Identity();
    backend->textureMatrix.Identity();
    backend->projectionIsOrtho = true;
    backend->ApplyModelViewMatrix();
    backend->ApplyProjectionMatrix();
    backend->viewportWidth = (int32_t)platform_getFramebufferWidth();
    backend->viewportHeight = (int32_t)platform_getEfbHeight();
    backend->SetTextureFactor(0xffffffff);
    backend->ConfigureTev();
    return backend;
}

void GXBackend::Exit()
{
    for (uint32_t i = 0; i < GX_MAX_TEXTURES; i++)
    {
        if (s_textures[i].gxData != NULL)
        {
            std::free(s_textures[i].gxData);
        }
    }

    std::memset(s_textures, 0, sizeof(s_textures));
    s_boundTexture = 0;
    s_clearAfterPresent = false;
}

void GXBackend::SetFogRange(float nearPlane, float farPlane)
{
    fogStart = nearPlane;
    fogEnd = farPlane;
    ApplyFog();
}

void GXBackend::SetFogColor(ZunColor color)
{
    fogColor = color;
    ApplyFog();
}

void GXBackend::ToggleVertexAttribute(uint8_t attr, bool enable)
{
    if (attr & VERTEX_ATTR_TEX_COORD)
    {
        attrs[VERTEX_ARRAY_TEX_COORD].enabled = enable;
    }
    if (attr & VERTEX_ATTR_DIFFUSE)
    {
        attrs[VERTEX_ARRAY_DIFFUSE].enabled = enable;
    }
    ConfigureTev();
}

void GXBackend::SetAttributePointer(VertexAttributeArrays attr, std::size_t stride, void *ptr)
{
    attrs[attr].ptr = ptr;
    attrs[attr].stride = stride;
    if (attr == VERTEX_ARRAY_POSITION)
    {
        attrs[attr].enabled = true;
    }
}

void GXBackend::ConfigureTev()
{
    const bool textured = attrs[VERTEX_ARRAY_TEX_COORD].enabled;
    const bool diffuse = attrs[VERTEX_ARRAY_DIFFUSE].enabled;

    GX_SetNumTexGens(textured ? 1 : 0);
    if (textured)
    {
        GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    }
    else
    {
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    }

    GX_SetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GX_SetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);

    if (textured)
    {
        if (rgbOp == COLOR_OP_REPLACE)
        {
            GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        }
        else if (rgbOp == COLOR_OP_ADD)
        {
            GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE,
                             diffuse ? GX_CC_RASC : GX_CC_KONST);
        }
        else
        {
            GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC,
                             diffuse ? GX_CC_RASC : GX_CC_KONST, GX_CC_ZERO);
        }

        if (alphaOp == COLOR_OP_REPLACE)
        {
            GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        }
        else if (alphaOp == COLOR_OP_ADD)
        {
            GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST,
                             diffuse ? GX_CA_RASA : GX_CA_A0);
        }
        else
        {
            GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA,
                             diffuse ? GX_CA_RASA : GX_CA_A0, GX_CA_ZERO);
        }
    }
    else
    {
        if (rgbOp == COLOR_OP_REPLACE)
        {
            GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        }
        else
        {
            GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        }

        GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    }

    GX_SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GX_SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
}

void GXBackend::SetColorOp(TextureOpComponent component, ColorOp op)
{
    if (component == COMPONENT_RGB)
    {
        rgbOp = op;
    }
    else
    {
        alphaOp = op;
    }
    ConfigureTev();
}

void GXBackend::SetTextureFactor(ZunColor factor)
{
    textureFactor = factor;
    GXColor color = ZunColorToGXColor(factor);
    GX_SetTevKColor(GX_KCOLOR0, color);
    GX_SetTevColor(GX_TEVREG0, color);
}

void GXBackend::SetTransformMatrix(TransformMatrix type, const ZunMatrix &mat)
{
    switch (type)
    {
    case MATRIX_MODEL:
        modelMatrix = mat;
        ApplyModelViewMatrix();
        break;
    case MATRIX_VIEW:
        viewMatrix = mat;
        ApplyModelViewMatrix();
        break;
    case MATRIX_PROJECTION:
        projMatrix = mat;
        projectionIsOrtho = std::fabs(mat.m[3][3]) > 0.5f;
        ApplyModelViewMatrix();
        ApplyProjectionMatrix();
        break;
    case MATRIX_TEXTURE:
        textureMatrix = mat;
        {
            Mtx tm;
            for (int row = 0; row < 3; row++)
            {
                for (int col = 0; col < 4; col++)
                {
                    tm[row][col] = mat.m[col][row];
                }
            }
            GX_LoadTexMtxImm(tm, GX_TEXMTX0, GX_MTX3x4);
        }
        break;
    }
}

void GXBackend::ApplyModelViewMatrix()
{
    ZunMatrix mv = viewMatrix * modelMatrix;
    Mtx m;

    for (int row = 0; row < 3; row++)
    {
        for (int col = 0; col < 4; col++)
        {
            m[row][col] = mv.m[col][row];
        }
    }

    if (!projectionIsOrtho)
    {
        for (int col = 0; col < 4; col++)
        {
            m[2][col] = -m[2][col];
        }
    }
    GX_LoadPosMtxImm(m, GX_PNMTX0);
    GX_SetCurrentMtx(GX_PNMTX0);
}

void GXBackend::ApplyProjectionMatrix()
{
    Mtx44 p;
    for (int row = 0; row < 4; row++)
    {
        for (int col = 0; col < 4; col++)
        {
            p[row][col] = projMatrix.m[col][row];
        }
    }

    if (!projectionIsOrtho)
    {
        for (int row = 0; row < 4; row++)
        {
            p[row][2] = -p[row][2];
        }

        const float zScale = projMatrix.m[2][2];
        const float zOffset = projMatrix.m[3][2];
        if (std::fabs(zScale + 1.0f) > 0.00001f && std::fabs(zScale - 1.0f) > 0.00001f)
        {
            projectionNear = -zOffset / (zScale + 1.0f);
            projectionFar = -zOffset / (zScale - 1.0f);
        }
    }

    for (int col = 0; col < 4; col++)
    {
        p[2][col] = 0.5f * (p[2][col] - p[3][col]);
    }

    GX_LoadProjectionMtx(p, projectionIsOrtho ? GX_ORTHOGRAPHIC : GX_PERSPECTIVE);
    ApplyFog();
}

void GXBackend::ApplyFog()
{
    /* Fog is disabled to match the Wii backend; keep stored values for later. */
    GXColor color = ZunColorToGXColor(fogColor);
    GX_SetFog(GX_FOG_NONE, 0.0f, 1.0f, 0.1f, 1.0f, color);
    (void)fogStart;
    (void)fogEnd;
}

void GXBackend::SetTextureFilter()
{
    /* Texture objects are created with linear filtering. */
}

void GXBackend::GetViewport(uint32_t *viewport)
{
    if (viewport == NULL)
    {
        return;
    }
    viewport[0] = (uint32_t)viewportX;
    viewport[1] = (uint32_t)viewportY;
    viewport[2] = (uint32_t)viewportWidth;
    viewport[3] = (uint32_t)viewportHeight;
}

void GXBackend::GetDepthRange(float *depthRange)
{
    if (depthRange == NULL)
    {
        return;
    }
    depthRange[0] = viewportNear;
    depthRange[1] = viewportFar;
}

void GXBackend::SetViewport(int32_t x, int32_t y, int32_t width, int32_t height)
{
    viewportX = x;
    viewportY = y;
    viewportWidth = width;
    viewportHeight = height;
    ApplyViewport();
}

void GXBackend::SetDepthRange(float nearPlane, float farPlane)
{
    viewportNear = nearPlane;
    viewportFar = farPlane;
    ApplyViewport();
}

void GXBackend::ApplyViewport()
{
    unsigned int efbHeight = platform_getEfbHeight();
    if (efbHeight == 0)
    {
        return;
    }

    const int32_t gxY = (int32_t)efbHeight - (viewportY + viewportHeight);
    GX_SetViewport((float)viewportX, (float)gxY, (float)viewportWidth, (float)viewportHeight, viewportNear,
                   viewportFar);
    GX_SetScissor((uint32_t)viewportX, (uint32_t)gxY, (uint32_t)viewportWidth, (uint32_t)viewportHeight);
}

void GXBackend::Enable(Capabilities cap)
{
    if (cap == CAPS_BLEND)
    {
        blendEnabled = true;
    }
    else if (cap == CAPS_DEPTH_TEST)
    {
        depthTestEnabled = true;
    }
    ApplyBlendAndDepthState();
}

bool GXBackend::HasError()
{
    return false;
}

void GXBackend::SetBlendMode(BlendMode mode)
{
    blendMode = mode;
    ApplyBlendAndDepthState();
}

void GXBackend::SetDepthMask(bool enable)
{
    depthMask = enable;
    ApplyBlendAndDepthState();
}

void GXBackend::SetDepthFunc(DepthFunc func)
{
    depthFunc = func;
    ApplyBlendAndDepthState();
}

void GXBackend::ApplyBlendAndDepthState()
{
    uint8_t gxDepthFunc = (depthFunc == DEPTH_FUNC_ALWAYS) ? GX_ALWAYS : GX_LEQUAL;
    GX_SetZMode(depthTestEnabled ? GX_TRUE : GX_FALSE, gxDepthFunc, depthMask ? GX_TRUE : GX_FALSE);

    if (blendEnabled)
    {
        if (blendMode == BLEND_ONE)
        {
            GX_SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
        }
        else
        {
            GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        }
    }
    else
    {
        GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    }
}

void GXBackend::SetClearDepth(float depth)
{
    /* GX clears depth to GX_MAX_Z24 during copy; Wii backend ignores this parameter. */
    (void)depth;
}

void GXBackend::SetClearColor(float r, float g, float b, float a)
{
    GXColor clearColor = {(uint8_t)(r * 255), (uint8_t)(g * 255), (uint8_t)(b * 255), (uint8_t)(a * 255)};
    GX_SetCopyClear(clearColor, GX_MAX_Z24);
}

void GXBackend::Clear(uint32_t clearBits)
{
    if ((clearBits & (CLEAR_COLOR_BUFFER | CLEAR_DEPTH_BUFFER)) != 0)
    {
        s_clearAfterPresent = true;
    }
}

GfxTextureHandle GXBackend::CreateTexture()
{
    for (uint32_t i = 0; i < GX_MAX_TEXTURES; i++)
    {
        if (!s_textures[i].allocated)
        {
            std::memset(&s_textures[i], 0, sizeof(s_textures[i]));
            s_textures[i].allocated = true;
            return GfxTextureHandle(i + 1);
        }
    }

    return GfxTextureHandle();
}

void GXBackend::BindTexture(GfxTextureHandle handle)
{
    uint32_t id = handle.id;
    if (id == 0 || id > GX_MAX_TEXTURES || !s_textures[id - 1].allocated)
    {
        s_boundTexture = 0;
        return;
    }

    s_boundTexture = id;
    GXTextureSlot *slot = &s_textures[id - 1];
    if (slot->valid)
    {
        GX_LoadTexObj(&slot->obj, GX_TEXMAP0);
    }
}

void GXBackend::DeleteTexture(GfxTextureHandle handle)
{
    uint32_t id = handle.id;
    if (id == 0 || id > GX_MAX_TEXTURES || !s_textures[id - 1].allocated)
    {
        return;
    }

    GXTextureSlot *slot = &s_textures[id - 1];
    if (s_boundTexture == id)
    {
        s_boundTexture = 0;
    }
    if (slot->gxData != NULL)
    {
        std::free(slot->gxData);
    }
    std::memset(slot, 0, sizeof(*slot));
}

void GXBackend::SetTextureImage(uint32_t width, uint32_t height, PixelFormat fmt, PixelDataType type,
                                const void *data)
{
    if (s_boundTexture == 0 || s_boundTexture > GX_MAX_TEXTURES)
    {
        return;
    }

    GXTextureSlot *slot = &s_textures[s_boundTexture - 1];
    if (!slot->allocated)
    {
        return;
    }

    slot->valid = false;
    if (width == 0 || height == 0 || width > 1024 || height > 1024)
    {
        return;
    }

    if (!UploadTiledTexture(slot, width, height, fmt, type, data))
    {
        return;
    }

    GX_InvalidateTexAll();
    GX_LoadTexObj(&slot->obj, GX_TEXMAP0);
}

void GXBackend::SetTextureSubImage(int32_t xoffset, int32_t yoffset, int32_t width, int32_t height,
                                   const void *data)
{
    /* TODO: tiled texture subimage updates deferred until after the first full-upload render milestone. */
    (void)xoffset;
    (void)yoffset;
    (void)width;
    (void)height;
    (void)data;
}

void GXBackend::ReadPixels(int32_t x, int32_t y, int32_t width, int32_t height, const void *pixels) 
{ 
    /* TODO: EFB read */ 
}

void GXBackend::Draw(PrimitiveType type, int32_t start, int32_t count)
{
    if (count <= 0 || attrs[VERTEX_ARRAY_POSITION].ptr == NULL)
    {
        return;
    }

    if (s_boundTexture != 0 && s_boundTexture <= GX_MAX_TEXTURES && s_textures[s_boundTexture - 1].valid)
    {
        GX_LoadTexObj(&s_textures[s_boundTexture - 1].obj, GX_TEXMAP0);
    }

    uint8_t gxPrim = (type == PRIM_TRIANGLE_STRIP) ? GX_TRIANGLESTRIP : GX_TRIANGLES;
    GX_Begin(gxPrim, GX_VTXFMT0, (uint16_t)count);
    for (int32_t i = 0; i < count; i++)
    {
        const int32_t vtx = start + i;

        const AttributeState &pos = attrs[VERTEX_ARRAY_POSITION];
        const float *p = (const float *)((const uint8_t *)pos.ptr + (size_t)vtx * pos.stride);
        GX_Position3f32(p[0], p[1], p[2]);

        if (attrs[VERTEX_ARRAY_DIFFUSE].enabled)
        {
            const AttributeState &diffuse = attrs[VERTEX_ARRAY_DIFFUSE];
            const uint8_t *rgba = (const uint8_t *)diffuse.ptr + (size_t)vtx * diffuse.stride;
            GX_Color4u8(rgba[0], rgba[1], rgba[2], rgba[3]);
        }
        else
        {
            GX_Color4u8(0xff, 0xff, 0xff, 0xff);
        }

        if (attrs[VERTEX_ARRAY_TEX_COORD].enabled)
        {
            const AttributeState &tc = attrs[VERTEX_ARRAY_TEX_COORD];
            const float *t = (const float *)((const uint8_t *)tc.ptr + (size_t)vtx * tc.stride);
            GX_TexCoord2f32(t[0], t[1]);
        }
        else
        {
            GX_TexCoord2f32(0.0f, 0.0f);
        }
    }
    GX_End();
}

void GXBackend::SwapBuffers()
{
    GX_DrawDone();
    GX_CopyDisp(platform_getFramebuffer(), s_clearAfterPresent ? GX_TRUE : GX_FALSE);
    s_clearAfterPresent = false;
    GX_Flush();
    VIDEO_WaitVSync();
}
