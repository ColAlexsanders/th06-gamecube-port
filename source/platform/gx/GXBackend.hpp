#pragma once
#include "../../game/modified/graphics/GfxInterface.hpp"

struct GXBackend : GfxInterface
{
    static GfxInterface *Init();
    virtual void Exit();
    ~GXBackend() override { Exit(); }

    void SetFogRange(float nearPlane, float farPlane) override;
    void SetFogColor(ZunColor color) override;
    void ToggleVertexAttribute(uint8_t attr, bool enable) override;
    void SetAttributePointer(VertexAttributeArrays attr, std::size_t stride, void *ptr) override;
    void SetColorOp(TextureOpComponent component, ColorOp op) override;
    void SetTextureFactor(ZunColor factor) override;
    void SetTransformMatrix(TransformMatrix type, const ZunMatrix &matrix) override;
    void SetTextureFilter() override;
    void GetViewport(uint32_t *viewport) override;
    void GetDepthRange(float *depthRange) override;
    void SetViewport(int32_t x, int32_t y, int32_t width, int32_t height) override;
    void SetDepthRange(float nearPlane, float farPlane) override;
    void Enable(Capabilities cap) override;
    bool HasError() override;
    void SetBlendMode(BlendMode mode) override;
    void SetDepthMask(bool enable) override;
    void SetDepthFunc(DepthFunc func) override;
    void SetClearDepth(float depth) override;
    void SetClearColor(float r, float g, float b, float a) override;
    void Clear(uint32_t clearBits) override;
    GfxTextureHandle CreateTexture() override;
    void BindTexture(GfxTextureHandle handle) override;
    void DeleteTexture(GfxTextureHandle handle) override;
    void SetTextureImage(uint32_t width, uint32_t height, PixelFormat fmt, PixelDataType type, const void *data) override;
    void SetTextureSubImage(int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, const void *data) override;
    void ReadPixels(int32_t x, int32_t y, int32_t width, int32_t height, const void *pixels) override;
    void Draw(PrimitiveType type, int32_t start, int32_t count) override;
    void SwapBuffers() override;

  private:
    struct AttributeState
    {
        void *ptr = nullptr;
        std::size_t stride = 0;
        bool enabled = false;
    } attrs[3];

    ZunColor textureFactor = 0xffffffff;
    ColorOp rgbOp = COLOR_OP_MODULATE;
    ColorOp alphaOp = COLOR_OP_MODULATE;
    BlendMode blendMode = BLEND_INV_SRC_ALPHA;
    bool blendEnabled = false;
    bool depthTestEnabled = false;
    bool depthMask = true;
    DepthFunc depthFunc = DEPTH_FUNC_LEQUAL;
    float fogStart = 1000.0f;
    float fogEnd = 5000.0f;
    float projectionNear = 100.0f;
    float projectionFar = 10000.0f;
    ZunColor fogColor = 0xffa0a0a0;

    ZunMatrix modelMatrix{};
    ZunMatrix viewMatrix{};
    ZunMatrix projMatrix{};
    ZunMatrix textureMatrix{};
    bool projectionIsOrtho = false;

    int32_t viewportX = 0;
    int32_t viewportY = 0;
    int32_t viewportWidth = 0;
    int32_t viewportHeight = 0;
    float viewportNear = 0.0f;
    float viewportFar = 1.0f;

    void ApplyModelViewMatrix();
    void ApplyProjectionMatrix();
    void ApplyViewport();
    void ApplyFog();
    void ApplyBlendAndDepthState();
    void ConfigureTev();
};
