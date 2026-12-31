#pragma once

// #include <d3d8.h>
// #include <d3dx8math.h>

#include "Surface.hpp"
#include "AnmIdx.hpp"
#include "AnmVm.hpp"
#include "GameManager.hpp"
#include "GameWindow.hpp"
#include "ZunEndian.hpp"
#include "ZunResult.hpp"
#include "ZunTimer.hpp"
#include <stdint.h>

struct TextureData
{
    GfxTextureHandle handle;
    const void *fileData;

    // Fields needed to compensate for inability to read back texture for alpha loading
    uint8_t *textureData;
    uint32_t width;
    uint32_t height;
    int32_t format;
};

// Endian-neutral version of ZunColor, for use with OpenGL
struct ColorData
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;

    ColorData()
    {
    }

    ColorData(ZunColor color)
    {
        a = (color >> 24);
        r = (color >> 16) & 0xFF;
        g = (color >> 8) & 0xFF;
        b = color & 0xFF;
    };
};
static_assert(sizeof(ColorData) == 0x04, "ColorData has additional padding between struct members");

// NOTE: Every usage of a position with RHW in EoSD simply sets RHW to 1.0f
// D3D8 interprets vertices with D3DFVF_XYZRHW as having already been transformed, so Zun
// uses RHW simply to draw polygons in an orthographic manner
// This has to be worked around, since OpenGL does transform vertices with vec4 positions
// With the workaround done, all uses of XYZRHW vertices should be replaceable with XYZ vertices

// structure of a vertex with SetVertexShade FVF set to D3DFVF_DIFFUSE | D3DFVF_XYZRHW
struct VertexDiffuseXyzrhw
{
    ZunVec4 position;
    ColorData diffuse;
};

// Structure of a vertex with SetVertexShade FVF set to D3DFVF_TEX1 | D3DFVF_XYZRHW
struct VertexTex1Xyzrhw
{
    ZunVec4 position;
    ZunVec2 textureUV;
};

// Structure of a vertex with SetVertexShade FVF set to D3DFVF_TEX1 | D3DFVF_DIFFUSE | D3DFVF_XYZRHW
struct VertexTex1DiffuseXyzrhw
{
    ZunVec4 position;
    ColorData diffuse;
    ZunVec2 textureUV;
};

// Structure of a vertex with SetVertexShade FVF set to D3DFVF_TEX1 | D3DFVF_DIFFUSE | D3DFVF_XYZ
struct VertexTex1DiffuseXyz
{
    ZunVec3 position;
    ColorData diffuse;
    ZunVec2 textureUV;
};

enum ProjectionMode
{
    PROJECTION_MODE_PERSPECTIVE,
    PROJECTION_MODE_ORTHOGRAPHIC
};

struct VertexAttribArrayState
{
    void *ptr;
    std::size_t stride;
};

enum DirtyRenderStateBitShifts
{
    DIRTY_FOG = 0,
    DIRTY_DEPTH_CONFIG = 1,
    DIRTY_VERTEX_ATTRIBUTE_ENABLE = 2,
    DIRTY_VERTEX_ATTRIBUTE_ARRAY = 3,
    DIRTY_COLOR_OP = 4,
    DIRTY_TEXTURE_FACTOR = 5,
    DIRTY_MODEL_MATRIX = 6,
    DIRTY_VIEW_MATRIX = 7,
    DIRTY_PROJECTION_MATRIX = 8,
    DIRTY_TEXTURE_MATRIX = 9,
};

struct AnmRawSprite
{
    LE<uint32_t> id;
    ZunVec2Raw offset;
    ZunVec2Raw size;
};

struct AnmRawScript
{
    LE<uint32_t> id;
    LE<uint32_t> firstInstruction;
};

struct AnmRawEntry
{
    LE<int32_t> numSprites;
    LE<int32_t> numScripts;
    uint32_t textureIdx;
    LE<int32_t> width;
    LE<int32_t> height;
    LE<uint32_t> format;
    LE<uint32_t> colorKey;
    LE<uint32_t> nameOffset;
    uint32_t spriteIdxOffset;
    LE<uint32_t> alphaNameOffset;
    LE<uint32_t> version;
    LE<uint32_t> unk1;
    LE<uint32_t> textureOffset;
    LE<uint32_t> hasData;
    LE<uint32_t> nextOffset;
    LE<uint32_t> unk2;
    // These last two are actually flexible sizes based off the first 2 variables
    LE<uint32_t> spriteOffsets[10];
    AnmRawScript scripts[10];
};

struct RenderVertexInfo
{
    ZunVec3 position;
    ZunVec2 textureUV;
};

struct AnmManager
{
    AnmManager();
    ~AnmManager();

    //    void ReleaseVertexBuffer();
    void SetupVertexBuffer();
    void FlushVertexBuffer();
    void ClearVertexBuffer();

    uint32_t spritesToDraw;
    VertexTex1Xyzrhw *vertexBufferStartPtr;
    VertexTex1Xyzrhw *vertexBufferEndPtr;
    VertexTex1Xyzrhw vertexBuffer[0x18000];

    uint32_t renderStateChangesThisFrame;
    uint32_t flushesThisFrame;
    ZunResult AddSpriteToDrawBuffer(VertexTex1Xyzrhw *vertices);

    ZunResult CreateEmptyTexture(int32_t textureIdx, uint32_t width, uint32_t height, int32_t textureFormat);
    ZunResult LoadTexture(int32_t textureIdx, const char *textureName, int32_t textureFormat, ZunColor colorKey);
    ZunResult LoadTextureAlphaChannel(int32_t textureIdx, const char *textureName, int32_t textureFormat, ZunColor colorKey);
    void ReleaseTexture(int32_t textureIdx);

    void SetAndExecuteScript(AnmVm *vm, const AnmRawInstr *beginingOfScript);
    
    void SetAndExecuteScriptIdx(AnmVm *vm, int32_t anmFileIdx)
    {
        vm->anmFileIndex = anmFileIdx;
        this->SetAndExecuteScript(vm, this->scripts[anmFileIdx]);
    }

    void InitializeAndSetSprite(AnmVm *vm, int32_t spriteIdx)
    {
        vm->Initialize();
        this->SetActiveSprite(vm, spriteIdx);
    }

    void BackendDrawCall()
    {
        if (this->dirtyFlags != 0)
        {
            this->UpdateDirtyStates();
        }

        g_GfxBackend->Draw(PRIM_TRIANGLE_STRIP, 0, 4);
    }

    // We need to do checks in these because they're called nearly every ANM draw call and otherwise
    //   we'd be constantly setting the dirty flag. The other global state sets are done less often
    //   and so they don't need the checks until UpdateDirtyStates.

    void SetVertexAttributes(uint8_t vertexShader)
    {
        this->dirtyEnabledVertexAttributes = vertexShader;

        if (this->dirtyEnabledVertexAttributes == this->enabledVertexAttributes)
        {
            this->dirtyFlags &= ~(1 << DIRTY_VERTEX_ATTRIBUTE_ENABLE);
            return;
        }

        this->dirtyFlags |= (1 << DIRTY_VERTEX_ATTRIBUTE_ENABLE);
    }

    void SetColorOp(TextureOpComponent component, ColorOp op)
    {
        this->dirtyColorOps[component] = op;

        if ((g_Supervisor.cfg.opts >> GCOS_NO_COLOR_COMP) & 1 ||
            this->dirtyColorOps[component] == this->colorOps[component])
        {
            dirtyFlags &= ~(1 << DIRTY_COLOR_OP);
            return;
        }

        dirtyFlags |= (1 << DIRTY_COLOR_OP);
    }

    void SetCurrentBlendMode(uint8_t blendMode)
    {
        this->currentBlendMode = blendMode;
    }

    void SetDepthMask(bool depthEnable)
    {
        if (this->dirtyDepthMask != depthEnable)
            this->FlushVertexBuffer();
        this->dirtyDepthMask = depthEnable;

        if ((g_Supervisor.cfg.opts >> GCOS_TURN_OFF_DEPTH_TEST) & 1 || this->dirtyDepthMask == this->depthMask)
        {
            return;
        }

        this->dirtyFlags |= (1 << DIRTY_DEPTH_CONFIG);
    }

    void SetDepthFunc(DepthFunc func)
    {
        if ((g_Supervisor.cfg.opts >> GCOS_TURN_OFF_DEPTH_TEST) & 1)
        {
            return;
        }

        this->dirtyDepthFunc = func;
        this->dirtyFlags |= (1 << DIRTY_DEPTH_CONFIG);
    }

    void SetCurrentTexture(GfxTextureHandle textureHandle)
    {
        if (this->currentTextureHandle != textureHandle)
        {
            this->FlushVertexBuffer();
            this->currentTextureHandle = textureHandle;
            g_GfxBackend->BindTexture(textureHandle);
        }
    }
    void SetCurrentSprite(const AnmLoadedSprite *sprite)
    {
        this->currentSprite = sprite;
    }

    void SetProjectionMode(ProjectionMode projectionMode)
    {
        if (this->projectionMode == projectionMode)
        {
            return;
        }

        this->FlushVertexBuffer();

        this->projectionMode = projectionMode;

        if (projectionMode == PROJECTION_MODE_ORTHOGRAPHIC)
        {
            ZunMatrix identityMatrix;

            memcpy(this->perspectiveMatrixBackup, this->dirtyTransformMatrices, sizeof(this->perspectiveMatrixBackup));

            identityMatrix.Identity();

            this->SetTransformMatrix(MATRIX_VIEW, identityMatrix);
            this->SetTransformMatrix(MATRIX_TEXTURE, identityMatrix);

            ZunMatrix inverseMatrix = inverseViewportMatrix();

            this->SetTransformMatrix(MATRIX_PROJECTION, inverseMatrix);

            return;
        }

        g_Supervisor.viewport.Set();

        this->SetTransformMatrix(MATRIX_VIEW, this->perspectiveMatrixBackup[MATRIX_VIEW]);
        this->SetTransformMatrix(MATRIX_PROJECTION, this->perspectiveMatrixBackup[MATRIX_PROJECTION]);
    }

    void SetFogRange(float nearPlane, float farPlane)
    {
        this->FlushVertexBuffer();
        this->dirtyFogNear = nearPlane;
        this->dirtyFogFar = farPlane;
        this->dirtyFlags |= (1 << DIRTY_FOG);
    }

    void SetFogColor(ZunColor color)
    {
        this->dirtyFogColor = color;
        this->dirtyFlags |= (1 << DIRTY_FOG);
    }

    void SetAttributePointer(VertexAttributeArrays attr, std::size_t stride, void *ptr)
    {
        this->dirtyAttribArrays[attr].ptr = ptr;
        this->dirtyAttribArrays[attr].stride = stride;

        if (!std::memcmp(&this->dirtyAttribArrays[attr], &this->attribArrays[attr], sizeof(*this->dirtyAttribArrays)))
        {
            return;
        }

        this->dirtyFlags |= (1 << DIRTY_VERTEX_ATTRIBUTE_ARRAY);
    }

    void SetTextureFactor(ZunColor factor)
    {
        if (this->dirtytTextureFactor != factor)
            this->FlushVertexBuffer();
        this->dirtytTextureFactor = factor;

        if (this->dirtytTextureFactor == this->textureFactor)
        {
            this->dirtyFlags &= ~(1 << DIRTY_TEXTURE_FACTOR);
            return;
        }

        this->dirtyFlags |= 1 << DIRTY_TEXTURE_FACTOR;
    }

    void SetTransformMatrix(TransformMatrix type, const ZunMatrix &matrix)
    {
        std::memcpy(&this->dirtyTransformMatrices[type], &matrix, sizeof(matrix));

        if (!std::memcmp(&this->transformMatrices[type], &matrix, sizeof(matrix)))
        {
            this->dirtyFlags &= ~(1 << (DIRTY_MODEL_MATRIX + (DirtyRenderStateBitShifts)type));
        }

        this->dirtyFlags |= 1 << (DIRTY_MODEL_MATRIX + (DirtyRenderStateBitShifts)type);
    }

    int32_t ExecuteScript(AnmVm *vm);
    ZunResult Draw(const AnmVm *vm);
    void DrawTextToSprite
    (
            uint32_t spriteDstIndex, 
            int32_t xPos, 
            int32_t yPos, 
            int32_t spriteWidth, 
            int32_t spriteHeight, 
            int32_t fontWidth,
            int32_t fontHeight, 
            ZunColor textColor, 
            ZunColor shadowColor, 
            const char *strToPrint
    );
    
    void DrawStringFormat(AnmVm *vm, ZunColor textColor, ZunColor shadowColor, const char *fmt, ...);
    void DrawStringFormat2(AnmVm *vm, ZunColor textColor, ZunColor shadowColor, const char *fmt, ...);
    void DrawVmTextFmt(AnmVm *vm, ZunColor textColor, ZunColor shadowColor, const char *fmt, ...);
    
    ZunResult DrawNoRotation(const AnmVm *vm);
    ZunResult DrawOrthographic(const AnmVm *vm, bool roundToPixel);
    ZunResult DrawFacingCamera(const AnmVm *vm);
    ZunResult Draw2(const AnmVm *vm);
    ZunResult Draw3(const AnmVm *vm);

    void LoadSprite(uint32_t spriteIdx, const AnmLoadedSprite *sprite);
    
    ZunResult SetActiveSprite(AnmVm *vm, uint32_t spriteIdx);

    void ReleaseSurfaces(void);
    ZunResult LoadSurface(int32_t surfaceIdx, const char *path);
    void ReleaseSurface(int32_t surfaceIdx);
    void CopySurfaceToBackBuffer(int32_t surfaceIdx, int32_t left, int32_t top, int32_t x, int32_t y);
    void CopySurfaceRectToBackBuffer(int32_t surfaceIdx, int32_t rectX, int32_t rectY, int32_t rectLeft, int32_t rectTop, int32_t width, int32_t height);

    void TranslateRotation(VertexTex1Xyzrhw *param_1, float x, float y, float sine, float cosine, float xOffset, float yOffset);

    void ReleaseAnm(int32_t anmIdx);
    ZunResult LoadAnm(int32_t anmIdx, const char *path, int32_t spriteIdxOffset);
    
    void ExecuteAnmIdx(AnmVm *vm, int32_t anmFileIdx)
    {
        vm->anmFileIndex = anmFileIdx;
        vm->pos = ZunVec3(0, 0, 0);
        vm->posOffset = ZunVec3(0, 0, 0);
        vm->fontHeight = 15;
        vm->fontWidth = 15;

        this->SetAndExecuteScript(vm, this->scripts[anmFileIdx]);
    }

    void SetRenderStateForVm(const AnmVm *vm);

    static Surface *LoadToSurfaceWithFormat(const char *filename, uint32_t format, uint8_t **fileData);
    static uint8_t *ExtractSurfacePixels(Surface *src, uint8_t pixelDepth);
    static void FlipSurface(Surface *surface);
    void ApplySurfaceToColorBuffer(Surface *src, const Rect &srcRect, const Rect &dstRect);
    // Creates, binds, and set parameters for a new texture
    void CreateTextureObject();
    void UpdateDirtyStates();

    AnmLoadedSprite sprites[2048];
    AnmVm virtualMachine;
    //    GLuint textures[264];
    //    void *imageDataArray[256];
    TextureData textures[264];
    int32_t maybeLoadedSpriteCount;
    const AnmRawInstr *scripts[2048];
    int32_t spriteIndices[2048];
    AnmRawEntry *anmFiles[128];
    uint32_t anmFilesSpriteIndexOffsets[128];
    Surface *surfaces[32];
    //    SDL_Surface *surfacesBis[32];
    //    D3DXIMAGE_INFO surfaceSourceInfo[32];
    // GLuint currentTextureHandle;
    GfxTextureHandle currentTextureHandle;
    GfxTextureHandle dummyTextureHandle;
    uint8_t currentBlendMode;
    ProjectionMode projectionMode;
    const AnmLoadedSprite *currentSprite;
    //    IDirect3DVertexBuffer8 *vertexBuffer;
    RenderVertexInfo vertexBufferContents[4];
    Surface *SurfaceConvertFormat(Surface *src, uint32_t format);

    // GfxInterface *gfxBackend;

  private:
    uint32_t dirtyFlags;
    float fogNear;
    float fogFar;
    ZunColor fogColor;
    bool depthMask;
    DepthFunc depthFunc;
    uint8_t enabledVertexAttributes;
    VertexAttribArrayState attribArrays[3];
    ColorOp colorOps[2];
    ZunColor textureFactor;
    ZunMatrix transformMatrices[4];

    float dirtyFogNear;
    float dirtyFogFar;
    ZunColor dirtyFogColor;
    bool dirtyDepthMask;
    DepthFunc dirtyDepthFunc;
    uint8_t dirtyEnabledVertexAttributes;
    VertexAttribArrayState dirtyAttribArrays[3];
    ColorOp dirtyColorOps[2];
    ZunColor dirtytTextureFactor;
    ZunMatrix dirtyTransformMatrices[4];

    ZunMatrix perspectiveMatrixBackup[4]; // Replaces matrix stack use for orthographic mode
};

extern AnmManager *g_AnmManager;
