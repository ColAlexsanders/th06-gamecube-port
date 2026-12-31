#include "MidiOutput.hpp"
#include "FileSystem.hpp"
#include "Supervisor.hpp"
#include "ZunMemory.hpp"
#include "i18n.hpp"
#include <stdint.h>
#include "utils.hpp"
#include "platform.h"

#include <cstdlib>
#include <cstring>

void MidiOutput::StartTimer(uint32_t delay, void (*cb)(void *), void *data)
{
    this->StopTimer();

    this->lastTimerTicks = platform_getTicks();

    if (cb != NULL)
    {
        /*
         * Timer stub - no actual timer implementation yet
         * this->timerId = SDL_AddTimer(delay, cb, data);
         */
    }
    else
    {
        /* this->timerId = SDL_AddTimer(delay, (SDL_TimerCallback)&MidiOutput::DefaultTimerCallback, this); */
    }
}

int32_t MidiOutput::StopTimer()
{
    return 1;
}

uint32_t MidiOutput::ReadVariableLength(uint8_t **curTrackDataCursor)
{
    uint32_t length;
    uint8_t tmp;

    length = 0;
    do
    {
        tmp = **curTrackDataCursor;
        *curTrackDataCursor = *curTrackDataCursor + 1;
        length = length * 0x80 + (tmp & 0x7f);
    } while ((tmp & 0x80) != 0);

    return length;
}

MidiOutput::MidiOutput()
{
    this->lastTimerTicks = 0;

    this->tracks = NULL;
    this->divisions = 0;
    this->tempo = 0;
    this->numTracks = 0;
    this->fadeOutVolumeMultiplier = 0;
    this->fadeOutLastSetVolume = 0;
    this->fadeOutFlag = false;

    for (int i = 0; i < ARRAY_SIZE_SIGNED(this->midiFileData); i++)
    {
        this->midiFileData[i] = NULL;
    }
}

MidiOutput::~MidiOutput()
{
    this->StopTimer();

    this->StopPlayback();
    this->ClearTracks();
    for (int32_t i = 0; i < 32; i++)
    {
        this->ReleaseFileData(i);
    }
}

ZunResult MidiOutput::ReadFileData(uint32_t idx, const char *path)
{
    if (g_Supervisor.cfg.musicMode != MIDI)
    {
        return ZUN_SUCCESS;
    }

    this->StopPlayback();
    this->ReleaseFileData(idx);

    this->midiFileData[idx] = FileSystem::OpenPath(path, false);

    if (this->midiFileData[idx] == NULL)
    {
        g_GameErrorContext.Log(TH_ERR_MIDI_FAILED_TO_READ_FILE, path);
        return ZUN_ERROR;
    }

    return ZUN_SUCCESS;
}

void MidiOutput::ReleaseFileData(uint32_t idx)
{
    std::free(this->midiFileData[idx]);

    this->midiFileData[idx] = NULL;
}

void MidiOutput::ClearTracks()
{
    int32_t trackIndex;
    uint8_t *data;
    MidiTrack *tracks;

    for (trackIndex = 0; trackIndex < this->numTracks; trackIndex++)
    {
        data = this->tracks[trackIndex].trackData;
        std::free(data);
    }

    tracks = this->tracks;
    std::free(tracks);
    this->tracks = NULL;
    this->numTracks = 0;
}

ZunResult MidiOutput::ParseFile(int32_t fileIdx)
{
    uint8_t hdrRaw[8];
    uint32_t trackLength;
    const uint8_t *currentCursor;
    const uint8_t *currentCursorTrack;
    const uint8_t *endOfHeaderPointer;
    int32_t trackIdx;
    uint32_t hdrLength;

    this->ClearTracks();
    currentCursor = this->midiFileData[fileIdx];
    if (currentCursor == NULL)
    {
        utils::DebugPrint2(TH_ERR_MIDI_NOT_LOADED);
        return ZUN_ERROR;
    }

    // Read midi header chunk
    // First, read the header len
    std::memcpy(&hdrRaw, currentCursor, 8);

    // Get a pointer to the end of the header chunk
    currentCursor += sizeof(hdrRaw);
    /*
     * MIDI files are big-endian, GameCube is little-endian
     * These need to be swapped
     */
    hdrLength = ((*(uint32_t *)(hdrRaw + 4) >> 24) & 0xFF) | ((*(uint32_t *)(hdrRaw + 4) >> 8) & 0xFF00) |
                ((*(uint32_t *)(hdrRaw + 4) << 8) & 0xFF0000) | ((*(uint32_t *)(hdrRaw + 4) << 24) & 0xFF000000);

    endOfHeaderPointer = currentCursor;
    currentCursor += hdrLength;

    // Read the format. Only three values of format are specified:
    //  0: the file contains a single multi-channel track
    //  1: the file contains one or more simultaneous tracks (or MIDI outputs) of a
    //  sequence
    //  2: the file contains one or more sequentially independent single-track
    //  patterns
    this->format = ((*(uint16_t *)endOfHeaderPointer >> 8) & 0xFF) | ((*(uint16_t *)endOfHeaderPointer << 8) & 0xFF00);

    // Read the divisions in this track. Note that this doesn't appear to support
    // "negative SMPTE format", which happens when the MSB is set.
    this->divisions = ((*(uint16_t *)(endOfHeaderPointer + 4) >> 8) & 0xFF) | ((*(uint16_t *)(endOfHeaderPointer + 4) << 8) & 0xFF00);
    // Read the number of tracks in this midi file.
    this->numTracks = ((*(uint16_t *)(endOfHeaderPointer + 2) >> 8) & 0xFF) | ((*(uint16_t *)(endOfHeaderPointer + 2) << 8) & 0xFF00);

    // Allocate this->divisions * 32 bytes.
    this->tracks = (MidiTrack *)ZunMemory::Alloc(sizeof(MidiTrack) * this->numTracks);
    std::memset(this->tracks, 0, sizeof(MidiTrack) * this->numTracks);
    for (trackIdx = 0; trackIdx < this->numTracks; trackIdx++)
    {
        currentCursorTrack = currentCursor;
        currentCursor += 8;

        // Read a track (MTrk) chunk.
        //
        // First, read the length of the chunk
        trackLength = ((*(uint32_t *)(currentCursorTrack + 4) >> 24) & 0xFF) | ((*(uint32_t *)(currentCursorTrack + 4) >> 8) & 0xFF00) |
                      ((*(uint32_t *)(currentCursorTrack + 4) << 8) & 0xFF0000) | ((*(uint32_t *)(currentCursorTrack + 4) << 24) & 0xFF000000);
        this->tracks[trackIdx].trackLength = trackLength;
        this->tracks[trackIdx].trackData = (uint8_t *)ZunMemory::Alloc(trackLength);
        this->tracks[trackIdx].trackPlaying = 1;
        std::memcpy(this->tracks[trackIdx].trackData, currentCursor, trackLength);
        currentCursor += trackLength;
    }
    this->tempo = 1'000'000;
    return ZUN_SUCCESS;
}

ZunResult MidiOutput::LoadFile(const char *midiPath)
{
    if (this->ReadFileData(0x1f, midiPath) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }

    this->ParseFile(0x1f);
    this->ReleaseFileData(0x1f);

    return ZUN_SUCCESS;
}

void MidiOutput::LoadTracks()
{
    int32_t trackIndex;
    MidiTrack *track = this->tracks;

    this->fadeOutVolumeMultiplier = 1.0;
    this->fadeOutFlag = false;
    this->elapsedMS = 0;
    this->tickBase = 0;

    for (trackIndex = 0; trackIndex < this->numTracks; trackIndex++, track++)
    {
        track->curTrackDataCursor = track->trackData;
        track->loopPointTarget = track->curTrackDataCursor;
        track->trackPlaying = true;
        track->nextMessageTimePos = MidiOutput::ReadVariableLength(&track->curTrackDataCursor);
    }
}

ZunResult MidiOutput::Play()
{
    if (this->tracks == NULL)
    {
        return ZUN_ERROR;
    }

    this->LoadTracks();
    this->midiOutDev.OpenDevice(0xFFFF'FFFF);
    this->StartTimer(1, NULL, NULL);

    return ZUN_SUCCESS;
}

ZunResult MidiOutput::StopPlayback()
{
    if (this->tracks == NULL)
    {
        return ZUN_ERROR;
    }
    else
    {
        this->StopTimer();
        this->midiOutDev.Close();

        return ZUN_SUCCESS;
    }
}

uint32_t MidiOutput::SetFadeOut(uint32_t ms)
{
    this->fadeOutVolumeMultiplier = 0.0;
    this->fadeOutInterval = ms;
    this->fadeOutElapsedMS = 0;
    this->fadeOutFlag = true;

    return 0;
}

// Windows EoSD relies solely on the number of times this function is called for timing,
//   assuming that there is exactly 1 ms between calls. In my testing, the time between
//   calls with the SDL timer actually ends up averaging to 1.08 ms and the MIDI playback
//   ends up noticeably slow, so the timing mechanism has been replaced with getting a
//   delta from SDL_GetTicks instead.
void MidiOutput::OnTimerElapsed()
{
    /*
     * GameCube stub - no SDL timer support
     * The full implementation would need a proper timer system
     */
    (void)this;
}

void MidiOutput::ProcessMsg(MidiTrack *track)
{
    int32_t curTrackLength;
    uint8_t arg1, arg2;
    uint8_t opcode, opcodeHigh, opcodeLow;
    uint8_t metaEventID;
    int32_t idx;
    uint8_t *sysExData;

    opcode = *track->curTrackDataCursor;
    if (opcode < MIDI_OPCODE_NOTE_OFF)
    {
        opcode = track->opcode;
    }
    else
    {
        track->curTrackDataCursor++;
    }

    // we AND the opcode to filter out the channel
    opcodeHigh = opcode & 0xf0;
    opcodeLow = opcode & 0x0f;
    switch (opcodeHigh)
    {
    case MIDI_OPCODE_SYSTEM_EXCLUSIVE:
        if (opcode == MIDI_OPCODE_SYSTEM_EXCLUSIVE)
        {
            curTrackLength = MidiOutput::ReadVariableLength(&track->curTrackDataCursor);

            sysExData = (uint8_t *)std::malloc(curTrackLength + 1);
            sysExData[0] = MIDI_OPCODE_SYSTEM_EXCLUSIVE;

            std::memcpy(sysExData + 1, track->curTrackDataCursor, curTrackLength);

            this->midiOutDev.SendLongMsg(sysExData, curTrackLength + 1);

            track->curTrackDataCursor += curTrackLength;

            std::free(sysExData);
        }
        else if (opcode == MIDI_OPCODE_SYSTEM_RESET)
        {
            // Meta-Event. In a MIDI file, SYSTEM_RESET gets reused as a
            // sort of escape code to introducde its own meta-events system,
            // which are events that make sense in the context of a MIDI
            // file, but not in the context of the MIDI protocol itself.
            metaEventID = *track->curTrackDataCursor;
            track->curTrackDataCursor++;
            curTrackLength = MidiOutput::ReadVariableLength(&track->curTrackDataCursor);

            // End of Track meta-event.
            if (metaEventID == 0x2f)
            {
                track->trackPlaying = false;
                return;
            }

            // Set Tempo meta-event.
            if (metaEventID == 0x51)
            {
                this->tickBase += (this->elapsedMS * this->divisions * 1000 / this->tempo);
                this->elapsedMS = 0;
                this->tempo = 0;

                for (idx = 0; idx < curTrackLength; idx++)
                {
                    this->tempo += this->tempo * 0x100 + *track->curTrackDataCursor;
                    track->curTrackDataCursor++;
                }

                break;
            }

            track->curTrackDataCursor += curTrackLength;
        }
        break;
    case MIDI_OPCODE_NOTE_OFF:
    case MIDI_OPCODE_NOTE_ON:
    case MIDI_OPCODE_POLYPHONIC_AFTERTOUCH:
    case MIDI_OPCODE_MODE_CHANGE:
    case MIDI_OPCODE_PITCH_BEND_CHANGE:
        arg1 = *track->curTrackDataCursor;
        track->curTrackDataCursor++;
        arg2 = *track->curTrackDataCursor;
        track->curTrackDataCursor++;
        break;
    case MIDI_OPCODE_PROGRAM_CHANGE:
    case MIDI_OPCODE_CHANNEL_AFTERTOUCH:
        arg1 = *track->curTrackDataCursor;
        track->curTrackDataCursor++;
        arg2 = 0;
        break;
    }

    switch (opcodeHigh)
    {
    case MIDI_OPCODE_NOTE_ON:
        if (arg2 != 0)
        {
            this->channels[opcodeLow].keyPressedFlags[arg1 >> 3] |= ZUN_BIT(arg1 & 7);
            break;
        }

        /* Fall through to MIDI_OPCODE_NOTE_OFF */
    case MIDI_OPCODE_NOTE_OFF:
        this->channels[opcodeLow].keyPressedFlags[arg1 >> 3] &= ~(ZUN_BIT(arg1 & 7));
        break;
    case MIDI_OPCODE_PROGRAM_CHANGE:
        // Program Change
        this->channels[opcodeLow].instrument = arg1;
        break;
    case MIDI_OPCODE_MODE_CHANGE:
        switch (arg1)
        {
        case 0:
            // Bank Select
            this->channels[opcodeLow].instrumentBank = arg2;
            break;
        case 7:
            // Channel Volume
            this->channels[opcodeLow].channelVolume = arg2;
            break;
        case 91:
            // Effects 1 Depth
            this->channels[opcodeLow].effectOneDepth = arg2;
            break;
        case 93:
            // Effects 3 Depth
            this->channels[opcodeLow].effectThreeDepth = arg2;
            break;
        case 10:
            // Pan
            this->channels[opcodeLow].pan = arg2;
            break;

        // EoSD doesn't actually use these last two for their intended purpose, instead
        //   using the breath controller to identify the target of a loop within the file and
        //   the foot controller to identify the loop point. Why did Zun do it like this
        //   instead of adding a meta event? Who knows...
        case 2:
            // Breath control
            for (int32_t i = 0; i < this->numTracks; i++)
            {
                this->tracks[i].loopPointTarget = this->tracks[i].curTrackDataCursor;
                this->tracks[i].loopPointTimePos = this->tracks[i].nextMessageTimePos;
            }
            this->loopPointTempo = this->tempo;
            this->loopPointMSCount = this->elapsedMS;
            this->loopPointBaseTicks = this->tickBase;

            break;
        case 4:
            // Foot controller
            for (int32_t i = 0; i < this->numTracks; i++)
            {
                this->tracks[i].curTrackDataCursor = this->tracks[i].loopPointTarget;
                this->tracks[i].nextMessageTimePos = this->tracks[i].loopPointTimePos;
            }
            this->tempo = this->loopPointTempo;
            this->elapsedMS = this->loopPointMSCount;
            this->tickBase = this->loopPointBaseTicks;

            break;
        }
        break;
    }

    if (opcode < MIDI_OPCODE_SYSTEM_EXCLUSIVE)
    {
        this->midiOutDev.SendShortMsg(opcode, arg1, arg2);
    }

    track->opcode = opcode;
    track->nextMessageTimePos += MidiOutput::ReadVariableLength(&track->curTrackDataCursor);
}

void MidiOutput::FadeOutSetVolume(int32_t volume)
{
    int32_t idx;
    int32_t volumeClamped;

    for (idx = 0; idx < ARRAY_SIZE_SIGNED(this->channels); idx++)
    {
        volumeClamped = (int32_t)(this->channels[idx].channelVolume * this->fadeOutVolumeMultiplier) + volume;

        if (volumeClamped < 0)
        {
            volumeClamped = 0;
        }
        else if (volumeClamped > 127)
        {
            volumeClamped = 127;
        }

        // 7: Controller value number for volume (with range 0 - 127)
        this->midiOutDev.SendShortMsg(MIDI_OPCODE_MODE_CHANGE | idx, 7, volumeClamped);
    }
}
