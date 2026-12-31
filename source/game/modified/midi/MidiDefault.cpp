#include "MidiDefault.hpp"
#include "GameErrorContext.hpp"
#include "i18n.hpp"

MidiDevice::MidiDevice()
{
    printedWarning = false;
}

MidiDevice::~MidiDevice()
{
}

bool MidiDevice::OpenDevice(uint32_t uDeviceId)
{
    (void)uDeviceId;

    if (!printedWarning)
    {
        g_GameErrorContext.Log(TH_ERR_NO_MIDI_SUPPORT);
        printedWarning = true;
    }

    return true;
}

ZunResult MidiDevice::Close()
{
    return ZUN_SUCCESS;
}

bool MidiDevice::SendLongMsg(const uint8_t *buf, uint32_t len)
{
    (void)buf;
    (void)len;

    return true;
}

bool MidiDevice::SendShortMsg(uint8_t midiStatus, uint8_t firstByte, uint8_t secondByte)
{
    (void)midiStatus;
    (void)firstByte;
    (void)secondByte;

    return true;
}
