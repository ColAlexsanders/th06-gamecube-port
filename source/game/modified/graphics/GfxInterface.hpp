#pragma once

#include "../ZunColor.hpp"
#include "../ZunMath.hpp"
#include <stdint.h>
#include <cstddef>

enum DepthFunc
{
    DEPTH_FUNC_LEQUAL,
    DEPTH_FUNC_ALWAYS
};

// Position is implied, since everything uses is anyway
enum VertexAttributeFlags
{
    VERTEX_ATTR_TEX_COORD = (1 << 0),
    VERTEX_ATTR_DIFFUSE = (1 << 1),
};

enum VertexAttributeArrays
{
    VERTEX_ARRAY_POSITION,
    VERTEX_ARRAY_TEX_COORD,
    VERTEX_ARRAY_DIFFUSE
};

enum ColorOp
{
    COLOR_OP_MODULATE,
    COLOR_OP_ADD,
    COLOR_OP_REPLACE
};

enum TextureOpComponent
{
    COMPONENT_RGB,
    COMPONENT_ALPHA
};

enum TransformMatrix
{
    MATRIX_MODEL,
    MATRIX_VIEW,
    MATRIX_PROJECTION,
    MATRIX_TEXTURE
};
enum BlendMode
{
    BLEND_INV_SRC_ALPHA,
    BLEND_ONE,
};
enum Capabilities
{
    CAPS_BLEND,
    CAPS_DEPTH_TEST
};

enum PrimitiveType
{
    PRIM_TRIANGLE_STRIP, // GL_TRIANGLE_STRIP
    PRIM_TRIANGLES,      // GL_TRIANGLES
};

enum ClearBits
{
    CLEAR_COLOR_BUFFER = 1,
    CLEAR_DEPTH_BUFFER = 2
};

enum PixelFormat
{
    PIXEL_RGBA,
    PIXEL_RGB
};

enum PixelDataType
{
    PIXEL_UNSIGNED_BYTE,
    PIXEL_UNSIGNED_SHORT_5_5_5_1,
    PIXEL_UNSIGNED_SHORT_5_6_5,
    PIXEL_UNSIGNED_SHORT_4_4_4_4
};
struct GfxTextureHandle
{
    uint32_t id = 0;

    constexpr GfxTextureHandle() = default;
    constexpr GfxTextureHandle(uint32_t id) : id(id)
    {
    }

    constexpr operator uint32_t() const
    {
        return id;
    }
    constexpr explicit operator bool() const
    {
        return id != 0;
    }
};

// Abstraction layer for graphics API calls
// It's supposed to be compatible with any state based graphics API
struct GfxInterface
{

    // the Init function can have any arbitrary name since you just have to add it to
    // the s_RenderBackends array in GameWindow.cpp, but it should return a pointer to
    // an instance of your implementation of GfxInterface if it succeeds and
    // call the destructor of that instance and return nullptr if it fails

    virtual ~GfxInterface() = default;
    // the destructor is called when the backend fails to initialize or when the program exits,
    // so it should clean up any resources that were allocated by the init function
    // The GL backends delete the SDL window and GL context, for example

    virtual void SetFogRange(float nearPlane, float farPlane) = 0;
    virtual void SetFogColor(ZunColor color) = 0;
    virtual void ToggleVertexAttribute(uint8_t attr, bool enable) = 0;
    virtual void SetAttributePointer(VertexAttributeArrays attr, std::size_t stride, void *ptr) = 0;
    virtual void SetColorOp(TextureOpComponent component, ColorOp op) = 0;
    virtual void SetTextureFactor(ZunColor factor) = 0;
    virtual void SetTransformMatrix(TransformMatrix type, const ZunMatrix &matrix) = 0;

    virtual void SetTextureFilter() = 0;

    virtual void GetViewport(uint32_t *viewport) = 0;
    virtual void GetDepthRange(float *depthRange) = 0;
    virtual void SetViewport(int32_t x, int32_t y, int32_t width, int32_t height) = 0;
    virtual void SetDepthRange(float nearPlane, float farPlane) = 0;

    virtual void Enable(Capabilities cap) = 0;

    virtual bool HasError() = 0;

    virtual void SetBlendMode(BlendMode mode) = 0;
    virtual void SetDepthMask(bool enable) = 0;
    virtual void SetDepthFunc(DepthFunc func) = 0;

    virtual void SetClearDepth(float depth) = 0;
    virtual void SetClearColor(float r, float g, float b, float a) = 0;
    virtual void Clear(uint32_t clearBits) = 0;

    virtual GfxTextureHandle CreateTexture() = 0;
    virtual void BindTexture(GfxTextureHandle handle) = 0;
    virtual void DeleteTexture(GfxTextureHandle handle) = 0;
    virtual void SetTextureImage(uint32_t width, uint32_t height, PixelFormat fmt, PixelDataType type, const void *data) = 0;

    // should read as unsigned byte RGB
    virtual void SetTextureSubImage(int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, const void *data) = 0;

    virtual void ReadPixels(int32_t x, int32_t y, int32_t width, int32_t height, const void *pixels) = 0;

    virtual void Draw(PrimitiveType type, int32_t start, int32_t count) = 0;
    virtual void SwapBuffers() = 0;
};
