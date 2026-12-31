#include "Controller.hpp"

#include "GCButtons.hpp"
#include "GameErrorContext.hpp"
#include "platform_controller.h"
#include "Supervisor.hpp"
#include "i18n.hpp"
#include "utils.hpp"

// DIFFABLE_STATIC(JOYCAPSA, g_JoystickCaps)
static uint16_t g_FocusButtonConflictState;
static uint8_t *keyboardState;

uint16_t Controller::GetJoystickCaps(void)
{
    //    JOYINFOEX pji;

    //    pji.dwSize = sizeof(JOYINFOEX);
    //    pji.dwFlags = JOY_RETURNALL;

    //    if (joyGetPosEx(0, &pji) != MMSYSERR_NOERROR)
    //    {
    //        GameErrorContext::Log(&g_GameErrorContext, TH_ERR_NO_PAD_FOUND);
    //        return 1;
    //    }
    //
    //    joyGetDevCapsA(0, &g_JoystickCaps, sizeof(g_JoystickCaps));
    return 0;
}

#define JOYSTICK_MIDPOINT(min, max) ((min + max) / 2)
#define JOYSTICK_BUTTON_PRESSED(button, x, y) (x > y ? button : 0)
#define JOYSTICK_BUTTON_PRESSED_INVERT(button, x, y) (x < y ? button : 0)
#define KEYBOARD_KEY_PRESSED(button, x) keyboardState[x] ? button : 0

uint16_t Controller::GetControllerInput(uint16_t buttons)
{
    /*
     * GameCube uses direct PAD input in GetInput()
     * This function is kept for compatibility but doesn't need to do anything
     * The actual input reading is done in GetInput()
     */
    (void)buttons;
    return buttons;
}

/* u32 Controller::SetButtonFromDirectInputJoystate(u16 *outButtons, i16 controllerButtonToTest,
                                                 enum TouhouButton touhouButton, const u8 *inputButtons)
{
    if (controllerButtonToTest < 0)
    {
        return 0;
    }

    *outButtons |= (inputButtons[controllerButtonToTest] & 0x80 ? touhouButton & 0xFFFF : 0);

    return inputButtons[controllerButtonToTest] & 0x80 ? touhouButton & 0xFFFF : 0;
} */

uint32_t Controller::SetButtonFromControllerInputs(uint16_t *outButtons, int16_t controllerButtonToTest,
                                              enum TouhouButton touhouButton, int chan)
{
    uint8_t pressed = 0;
    const uint8_t *controllerState;

    if (controllerButtonToTest < 0)
    {
        return 0;
    }

    controllerState = Controller::GetControllerState();

    if (controllerState != NULL && controllerButtonToTest >= 0 && controllerButtonToTest < 12)
    {
        pressed = controllerState[controllerButtonToTest];
    }

    *outButtons |= pressed ? touhouButton & 0xFFFF : 0;

    return pressed ? touhouButton & 0xFFFF : 0;
}

static uint8_t g_ControllerData[12]; /* 12 buttons in GCButton enum */

// This is for rebinding keys
const uint8_t *Controller::GetControllerState()
{
    uint32_t connectedPads = platform_controller_scan();
    int i;

    /* Get the first connected controller. */
    if (g_Supervisor.gameControllerChannel >= 0 && g_Supervisor.gameControllerChannel < 4)
    {
        if (connectedPads & (1u << g_Supervisor.gameControllerChannel))
        {
            uint32_t buttons = platform_controller_buttons_down(g_Supervisor.gameControllerChannel);

            /* Map GC buttons to our enum. */
            for (i = 0; i < 12; i++)
            {
                g_ControllerData[i] = (buttons & (1u << i)) ? 0x80 : 0;
            }
        }
    }

    return g_ControllerData;
}

uint16_t Controller::GetInput(void)
{
    uint16_t buttons = 0;
    uint32_t connectedPads;
    int chan;

    /* Get active controller channel. */
    connectedPads = platform_controller_scan();
    for (chan = 0; chan < 4; chan++)
    {
        if (connectedPads & (1u << chan))
        {
            g_Supervisor.gameControllerChannel = chan;
            break;
        }
    }

    if (chan >= 4)
    {
        g_Supervisor.gameControllerChannel = -1;
        return 0;
    }

    /* Get button state from the platform controller wrapper. */
    uint32_t downButtons = platform_controller_buttons_down(g_Supervisor.gameControllerChannel);
    uint32_t heldButtons = platform_controller_buttons_held(g_Supervisor.gameControllerChannel);

    /* Map controller buttons. */
    if (downButtons & (1u << (int)GCButton::A)) buttons |= TH_BUTTON_SHOOT;
    if (downButtons & (1u << (int)GCButton::B)) buttons |= TH_BUTTON_BOMB;
    if (heldButtons & (1u << (int)GCButton::Z)) buttons |= TH_BUTTON_FOCUS;
    if (downButtons & (1u << (int)GCButton::Start)) buttons |= TH_BUTTON_MENU;
    if (heldButtons & (1u << (int)GCButton::DPadUp)) buttons |= TH_BUTTON_UP;
    if (heldButtons & (1u << (int)GCButton::DPadDown)) buttons |= TH_BUTTON_DOWN;
    if (heldButtons & (1u << (int)GCButton::DPadLeft)) buttons |= TH_BUTTON_LEFT;
    if (heldButtons & (1u << (int)GCButton::DPadRight)) buttons |= TH_BUTTON_RIGHT;
    if (downButtons & (1u << (int)GCButton::Y)) buttons |= TH_BUTTON_SKIP;

    /* Get analog stick values. */
    int16_t stickX = platform_controller_stick_x(g_Supervisor.gameControllerChannel);
    int16_t stickY = platform_controller_stick_y(g_Supervisor.gameControllerChannel);

    /* Deadzone for stick. */
    const int16_t deadzone = 40;
    if (stickX > deadzone) buttons |= TH_BUTTON_RIGHT;
    if (stickX < -deadzone) buttons |= TH_BUTTON_LEFT;
    if (stickY < -deadzone) buttons |= TH_BUTTON_UP;
    if (stickY > deadzone) buttons |= TH_BUTTON_DOWN;

    /* Directional combinations. */
    if ((buttons & TH_BUTTON_UP) && (buttons & TH_BUTTON_LEFT)) buttons |= TH_BUTTON_UP_LEFT;
    if ((buttons & TH_BUTTON_UP) && (buttons & TH_BUTTON_RIGHT)) buttons |= TH_BUTTON_UP_RIGHT;
    if ((buttons & TH_BUTTON_DOWN) && (buttons & TH_BUTTON_LEFT)) buttons |= TH_BUTTON_DOWN_LEFT;
    if ((buttons & TH_BUTTON_DOWN) && (buttons & TH_BUTTON_RIGHT)) buttons |= TH_BUTTON_DOWN_RIGHT;

    /* Handle focus button conflict (Z + A/B). */
    if ((buttons & TH_BUTTON_FOCUS) && (buttons & (TH_BUTTON_SHOOT | TH_BUTTON_BOMB)))
    {
        /* Focus conflict handling. */
    }

    return buttons;
}

void Controller::ResetKeyboard(void)
{
    /* GameCube has no physical keyboard - this is a no-op */
}
