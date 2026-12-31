#pragma once

#include "../ZunResult.hpp"
#include <stdint.h>

// The MIDI interface used if a specific platform MIDI API is not supported
// Obviously can't do much, but something needs to be linked

struct MidiDevice
{
  public:
    MidiDevice();
    ~MidiDevice();

    ZunResult Close();
    bool OpenDevice(uint32_t uDeviceId);
    bool SendShortMsg(uint8_t midiStatus, uint8_t firstByte, uint8_t secondByte);
    bool SendLongMsg(const uint8_t *buf, uint32_t len);

  private:
    bool printedWarning;
};
