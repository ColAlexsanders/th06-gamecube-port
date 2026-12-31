#pragma once

#include "GCButtons.hpp"
#include "Surface.hpp"
#include "Chain.hpp"
#include "Controller.hpp"
#include "MidiOutput.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include <stdint.h>
#include "pbg3/Pbg3Archive.hpp"

#define GAME_VERSION 0x102

enum GameConfigOptsShifts
{
    GCOS_USE_D3D_HW_TEXTURE_BLENDING = 0x0,
    GCOS_DONT_USE_VERTEX_BUF = 0x1,
    GCOS_FORCE_16BIT_COLOR_MODE = 0x2,
    GCOS_CLEAR_BACKBUFFER_ON_REFRESH = 0x3,
    GCOS_DISPLAY_MINIMUM_GRAPHICS = 0x4,
    GCOS_SUPPRESS_USE_OF_GOROUD_SHADING = 0x5,
    GCOS_TURN_OFF_DEPTH_TEST = 0x6,
    GCOS_FORCE_60FPS = 0x7,
    GCOS_NO_COLOR_COMP = 0x8,
    GCOS_REFERENCE_RASTERIZER_MODE = 0x9,
    GCOS_DONT_USE_FOG = 0xa,
    GCOS_NO_DIRECTINPUT_PAD = 0xb,
};

struct ControllerMapping
{
    int16_t shootButton;
    int16_t bombButton;
    int16_t focusButton;
    int16_t menuButton;
    int16_t upButton;
    int16_t downButton;
    int16_t leftButton;
    int16_t rightButton;
    int16_t skipButton;
};

enum MusicMode
{
    OFF = 0,
    WAV = 1,
    MIDI = 2
};

struct GameConfiguration
{
    ControllerMapping controllerMapping;
    // Always 0x102 for 1.02
    int32_t version;
    uint8_t lifeCount;
    uint8_t bombCount;
    uint8_t colorMode16bit;
    uint8_t musicMode;
    uint8_t playSounds;
    uint8_t defaultDifficulty;
    uint8_t windowed;
    // 0 = fullspeed, 1 = 1/2 speed, 2 = 1/4 speed.
    uint8_t frameskipConfig;
    int16_t padXAxis;
    int16_t padYAxis;
    int8_t unk[16];
    // GameConfigOpts bitfield.
    uint32_t opts;

    uint32_t IsSoftwareTexturing()
    {
        return (this->opts >> GCOS_NO_COLOR_COMP & 1) | (this->opts >> GCOS_USE_D3D_HW_TEXTURE_BLENDING & 1);
    }
};

#define IN_PBG3_INDEX 0
#define MD_PBG3_INDEX 1
#define ST_PBG3_INDEX 2
#define CM_PBG3_INDEX 4
#define ED_PBG3_INDEX 5

typedef char Pbg3ArchiveName[32];

enum SupervisorState
{
    SUPERVISOR_STATE_INIT,
    SUPERVISOR_STATE_MAINMENU,
    SUPERVISOR_STATE_GAMEMANAGER,
    SUPERVISOR_STATE_GAMEMANAGER_REINIT,
    SUPERVISOR_STATE_EXITSUCCESS,
    SUPERVISOR_STATE_EXITERROR,
    SUPERVISOR_STATE_RESULTSCREEN,
    SUPERVISOR_STATE_RESULTSCREEN_FROMGAME,
    SUPERVISOR_STATE_MAINMENU_REPLAY,
    SUPERVISOR_STATE_MUSICROOM,
    SUPERVISOR_STATE_ENDING,
};

struct Supervisor
{
    static ZunResult RegisterChain();
    static ChainCallbackResult OnUpdate(Supervisor *s);
    static ChainCallbackResult OnDraw(Supervisor *s);
    static ZunResult AddedCallback(Supervisor *s);
    static ZunResult DeletedCallback(Supervisor *s);
    static void DrawFpsCounter();

    bool ReadMidiFile(uint32_t midiFileIdx, const char *path);
    ZunResult PlayMidiFile(int32_t midiFileIdx);
    ZunResult PlayAudio(const char *path);
    ZunResult StopAudio();
    ZunResult FadeOutMusic(float fadeOutSeconds);

    static ZunResult SetupDInput(Supervisor *s);

    int32_t LoadPbg3(int32_t pbg3FileIdx, const char *filename);
    void ReleasePbg3(int32_t pbg3FileIdx);

    ZunResult LoadConfig(const char *path);

    void TickTimer(int32_t *frames, float *subframes);

    float FramerateMultiplier() const
    {
        return this->effectiveFramerateMultiplier;
    }

    uint32_t RedrawWholeFrame() const
    {
        // SDL makes no guarantees about frame state after buffer swap,
        //   and Wayland will "reuse" old framebuffers in a nondeterministic
        //   way, so we're basically required to always redraw to avoid UI corruption
        return (this->cfg.opts >> GCOS_CLEAR_BACKBUFFER_ON_REFRESH & 1) |
               (this->cfg.opts >> GCOS_DISPLAY_MINIMUM_GRAPHICS & 1) | 1;
    }

    uint32_t ShouldRunAt60Fps() const
    {
        return (this->cfg.opts >> GCOS_FORCE_60FPS & 1) || this->vsyncEnabled;
    }

    //    HINSTANCE hInstance;
    //    PDIRECT3D8 d3dIface;
    //    PDIRECT3DDEVICE8 d3dDevice;
    //    LPDIRECTINPUT8 dinputIface;
    //    LPDIRECTINPUTDEVICE8A keyboard;
    //    LPDIRECTINPUTDEVICE8A controller;
    int gameControllerChannel;
    //    DIDEVCAPS controllerCaps;
    //    SDL_Window *gameWindow;
    ZunMatrix viewMatrix;
    ZunMatrix projectionMatrix;
    ZunViewport viewport;
    //    D3DPRESENT_PARAMETERS presentParameters;
    GameConfiguration cfg;
    GameConfiguration defaultConfig;
    int32_t calcCount;
    int32_t wantedState;
    int32_t curState;
    int32_t wantedState2;

    int32_t unk194;
    int32_t unk198;
    bool isInEnding;

    int32_t vsyncEnabled;
    uint32_t lastFrameTime;
    float effectiveFramerateMultiplier;
    float framerateMultiplier;

    /* MidiOutput for audio/MIDI playback (stubbed for GameCube) */
    MidiOutput *midiOutput;

    float unk1b4;
    float unk1b8;

    Pbg3Archive *pbg3Archives[16];
    Pbg3ArchiveName pbg3ArchiveNames[16];

    uint8_t hasD3dHardwareVertexProcessing;
    uint8_t colorMode16Bits;

    uint32_t startupTimeBeforeMenuMusic;
    //    D3DCAPS8 d3dCaps;
};

extern ControllerMapping g_ControllerMapping;
extern Supervisor g_Supervisor;
extern uint16_t g_LastFrameInput;
extern uint16_t g_CurFrameInput;
extern uint16_t g_IsEigthFrameOfHeldInput;
extern Surface *g_TextBufferSurface;
extern uint16_t g_NumOfFramesInputsWereHeld;
