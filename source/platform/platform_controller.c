#include "platform_controller.h"

#include <gccore.h>

/* Button bit order matches GCButton in source/game/modified/GCButtons.hpp. */
static const uint32_t kPadButtonBits[12] = {
    PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y,
    PAD_BUTTON_START, PAD_TRIGGER_Z, PAD_TRIGGER_L, PAD_TRIGGER_R,
    PAD_BUTTON_UP, PAD_BUTTON_DOWN, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT
};

static uint32_t TranslatePadButtons(uint32_t padButtons)
{
    uint32_t translated = 0;

    for (int i = 0; i < 12; i++)
    {
        if (padButtons & kPadButtonBits[i])
        {
            translated |= 1u << i;
        }
    }

    return translated;
}

uint32_t platform_controller_scan(void)
{
    uint32_t connected = PAD_ScanPads();
    uint32_t channels = 0;

    for (int channel = 0; channel < PAD_CHANMAX; channel++)
    {
        if (connected & (1u << (31 - channel)))
        {
            channels |= 1u << channel;
        }
    }

    return channels;
}

uint32_t platform_controller_buttons_down(int channel)
{
    if (channel < 0 || channel >= PAD_CHANMAX)
    {
        return 0;
    }

    return TranslatePadButtons(PAD_ButtonsDown(channel));
}

uint32_t platform_controller_buttons_held(int channel)
{
    if (channel < 0 || channel >= PAD_CHANMAX)
    {
        return 0;
    }

    return TranslatePadButtons(PAD_ButtonsHeld(channel));
}

int16_t platform_controller_stick_x(int channel)
{
    if (channel < 0 || channel >= PAD_CHANMAX)
    {
        return 0;
    }

    return PAD_StickX(channel);
}

int16_t platform_controller_stick_y(int channel)
{
    if (channel < 0 || channel >= PAD_CHANMAX)
    {
        return 0;
    }

    return PAD_StickY(channel);
}
