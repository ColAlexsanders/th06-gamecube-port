#pragma once

#include "ZunResult.hpp"
#include <stdint.h>

#include "midi/MidiDefault.hpp"

enum MidiOpcode
{
    MIDI_OPCODE_CHANNEL_1 = 0x01,
    MIDI_OPCODE_CHANNEL_2 = 0x02,
    MIDI_OPCODE_CHANNEL_3 = 0x03,
    MIDI_OPCODE_CHANNEL_4 = 0x04,
    MIDI_OPCODE_CHANNEL_5 = 0x05,
    MIDI_OPCODE_CHANNEL_6 = 0x06,
    MIDI_OPCODE_CHANNEL_7 = 0x07,
    MIDI_OPCODE_CHANNEL_8 = 0x08,
    MIDI_OPCODE_CHANNEL_9 = 0x09,
    MIDI_OPCODE_CHANNEL_A = 0x0A,
    MIDI_OPCODE_CHANNEL_B = 0x0B,
    MIDI_OPCODE_CHANNEL_C = 0x0C,
    MIDI_OPCODE_CHANNEL_D = 0x0D,
    MIDI_OPCODE_CHANNEL_E = 0x0E,
    MIDI_OPCODE_CHANNEL_F = 0x0F,
    MIDI_OPCODE_NOTE_OFF = 0x80,
    MIDI_OPCODE_NOTE_ON = 0x90,
    MIDI_OPCODE_POLYPHONIC_AFTERTOUCH = 0xA0,
    MIDI_OPCODE_MODE_CHANGE = 0xB0,
    MIDI_OPCODE_PROGRAM_CHANGE = 0xC0,
    MIDI_OPCODE_CHANNEL_AFTERTOUCH = 0xD0,
    MIDI_OPCODE_PITCH_BEND_CHANGE = 0xE0,
    MIDI_OPCODE_SYSTEM_EXCLUSIVE = 0xF0,
    MIDI_OPCODE_MIDI_TIME_CODE_QTR_FRAME = 0xF1,
    MIDI_OPCODE_SONG_POSITION_POINTER = 0xF2,
    MIDI_OPCODE_SONG_SELECT = 0xF3,
    MIDI_OPCODE_RESERVED_F4 = 0xF4,
    MIDI_OPCODE_RESERVED_F5 = 0xF5,
    MIDI_OPCODE_TUNE_REQUEST = 0xF6,
    MIDI_OPCODE_END_OF_SYSEX = 0xF7,
    MIDI_OPCODE_TIMING_CLOCK = 0xF8,
    MIDI_OPCODE_RESERVED_F9 = 0xF9,
    MIDI_OPCODE_START = 0xFA,
    MIDI_OPCODE_CONTINUE = 0xFB,
    MIDI_OPCODE_STOP = 0xFC,
    MIDI_OPCODE_RESERVED_FD = 0xFD,
    MIDI_OPCODE_ACTIVE_SENSING = 0xFE,
    MIDI_OPCODE_SYSTEM_RESET = 0xFF,
};

struct MidiTrack
{
    bool trackPlaying;
    uint32_t nextMessageTimePos;
    uint32_t trackLength;
    uint8_t opcode;
    uint8_t *trackData;
    uint8_t *curTrackDataCursor;
    uint8_t *loopPointTarget;
    uint32_t loopPointTimePos;
};

struct MidiChannel
{
    uint8_t keyPressedFlags[16];
    uint8_t instrument;
    uint8_t instrumentBank;
    uint8_t pan;
    uint8_t effectOneDepth;
    uint8_t effectThreeDepth;
    uint8_t channelVolume;
};

struct MidiOutput
{
    MidiOutput();
    ~MidiOutput();

    int32_t StopTimer();
    void StartTimer(uint32_t delay, void (*cb)(void *), void *data);

    void OnTimerElapsed();

    ZunResult StopPlayback();
    void LoadTracks();
    void ClearTracks();
    ZunResult ReadFileData(uint32_t idx, const char *path);
    void ReleaseFileData(uint32_t idx);
    void ProcessMsg(MidiTrack *track);

    ZunResult ParseFile(int32_t idx);
    ZunResult LoadFile(const char *midiPath);
    ZunResult Play();

    uint32_t SetFadeOut(uint32_t ms);
    void FadeOutSetVolume(int32_t volume);

    static uint32_t ReadVariableLength(uint8_t **curTrackDataCursor);

    /* Timer stub - no SDL timers on GameCube */
    uint32_t lastTimerTicks;

    uint8_t *midiFileData[32];
    int32_t numTracks;
    uint32_t format;
    int32_t divisions;
    int32_t tempo;
    uint64_t elapsedMS;
    uint64_t tickBase;
    MidiTrack *tracks;
    MidiDevice midiOutDev;
    MidiChannel channels[16];
    float fadeOutVolumeMultiplier;
    uint32_t fadeOutLastSetVolume;
    bool fadeOutFlag;
    int32_t fadeOutInterval;
    int32_t fadeOutElapsedMS;
    uint32_t loopPointTempo;
    uint64_t loopPointMSCount;
    uint64_t loopPointBaseTicks;
};
