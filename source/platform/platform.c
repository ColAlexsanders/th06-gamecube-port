#include "platform.h"

#include <gccore.h>
#include <ogc/timesupp.h>
#include <malloc.h>
#include <string.h>
#include <unistd.h>

#define FIFO_SIZE (256 * 1024)

static GXRModeObj *s_rmode = NULL;
static void *s_framebuffer = NULL;
static void *s_fifo = NULL;
static int s_displayInitialized = 0;

// --- Display ---
void platform_initDisplay(void)
{
    if (s_displayInitialized)
    {
        return;
    }

    VIDEO_Init();
    s_rmode = VIDEO_GetPreferredMode(NULL);
    s_framebuffer = MEM_K0_TO_K1(SYS_AllocateFramebuffer(s_rmode));

    VIDEO_Configure(s_rmode);
    VIDEO_SetNextFramebuffer(s_framebuffer);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (s_rmode->viTVMode & VI_NON_INTERLACE)
    {
        VIDEO_WaitVSync();
    }

    s_fifo = MEM_K0_TO_K1(memalign(32, FIFO_SIZE));
    memset(s_fifo, 0, FIFO_SIZE);
    GX_Init(s_fifo, FIFO_SIZE);

    /* Initial clear color before the game backend sets its own. */
    GXColor clearColor = {32, 32, 64, 255};
    GX_SetCopyClear(clearColor, 0x00ffffff);
    GX_SetViewport(0, 0, s_rmode->fbWidth, s_rmode->efbHeight, 0, 1);
    GX_SetDispCopyYScale((float)s_rmode->xfbHeight / (float)s_rmode->efbHeight);
    GX_SetScissor(0, 0, s_rmode->fbWidth, s_rmode->efbHeight);
    GX_SetDispCopySrc(0, 0, s_rmode->fbWidth, s_rmode->efbHeight);
    GX_SetDispCopyDst(s_rmode->fbWidth, s_rmode->xfbHeight);
    GX_SetCopyFilter(s_rmode->aa, s_rmode->sample_pattern, GX_TRUE, s_rmode->vfilter);
    GX_SetFieldMode(s_rmode->field_rendering, ((s_rmode->viHeight == 2 * s_rmode->xfbHeight) ? GX_ENABLE : GX_DISABLE));
    GX_SetCullMode(GX_CULL_NONE);
    GX_CopyDisp(s_framebuffer, GX_TRUE);
    GX_SetDispCopyGamma(GX_GM_1_0);

    s_displayInitialized = 1;
}

void *platform_getFramebuffer(void)
{
    return s_framebuffer;
}

unsigned int platform_getFramebufferWidth(void)
{
    return s_rmode ? s_rmode->fbWidth : 0;
}

unsigned int platform_getEfbHeight(void)
{
    return s_rmode ? s_rmode->efbHeight : 0;
}

void platform_shutdownDisplay(void) {  }
void platform_initRenderer(void)    {  }
void platform_fontInit(void)        {  }
// --- Input ---
void platform_pollInput(void)       {  }
int  platform_keyDown(int key)      { return 0; }
int  platform_mouseX(void)         { return 0; }
int  platform_mouseY(void)         { return 0; }

// --- Audio ---
void platform_playSound(int sound_id) {  }
void platform_stopSound(int sound_id) {  }
void platform_playMusic(int track_id) {  }

// --- Timing ---
unsigned int platform_getTicks(void)
{
    return (unsigned int)ticks_to_millisecs(gettime());
}

void platform_delay(int ms)
{  
    usleep(ms * 1000); 
}
