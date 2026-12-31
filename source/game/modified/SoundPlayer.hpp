#pragma once

#include "ZunResult.hpp"
#include <stdint.h>
#include <atomic>
#include <mutex>
#include <thread>

enum SoundIdx
{
    NO_SOUND = -1,
    SOUND_SHOOT = 0,
    SOUND_1 = 1,
    SOUND_2 = 2,
    SOUND_3 = 3,
    SOUND_PICHUN = 4,
    SOUND_5 = 5,
    SOUND_BOMB_REIMARI = 6,
    SOUND_7 = 7,
    SOUND_8 = 8,
    SOUND_SHOOT_BOSS = 9,
    SOUND_SELECT = 10,
    SOUND_BACK = 11,
    SOUND_MOVE_MENU = 12,
    SOUND_BOMB_REIMU_A = 13,
    SOUND_BOMB = 14,
    SOUND_F = 15,
    SOUND_BOSS_LASER = 16,
    SOUND_BOSS_LASER_2 = 17,
    SOUND_12 = 18,
    SOUND_BOMB_MARISA_B = 19,
    SOUND_TOTAL_BOSS_DEATH = 20,
    SOUND_15 = 21,
    SOUND_16 = 22,
    SOUND_17 = 23,
    SOUND_18 = 24,
    SOUND_WTF_IS_THAT_LMAO = 25,
    SOUND_1A = 26,
    SOUND_1B = 27,
    SOUND_1UP = 28,
    SOUND_1D = 29,
    SOUND_GRAZE = 30,
    SOUND_POWERUP = 31,
};

struct SoundBufferIdxVolume
{
    int32_t bufferIdx;
    int16_t volume;
};

struct SoundData
{
    int16_t *samples;
    uint32_t pos;
    uint32_t len;
    bool isPlaying;
};

struct WavData
{
    void *fileStream; /* Placeholder for file stream - SDL_RWops replacement */
    uint32_t dataStartOffset;
    uint32_t samples;
};

struct MusicStream
{
    WavData srcWav;
    uint32_t pos;
    uint32_t loopStart;
    uint32_t loopEnd;
    uint32_t fadeoutLen;
    uint32_t fadeoutProgress;
};

struct SoundPlayer
{
    SoundPlayer();

    ZunResult InitializeDSound();
    ZunResult InitSoundBuffers();
    ZunResult Release(void);

    ZunResult LoadSound(int32_t idx, const char *path, float volumeMultiplier);
    void PlaySounds();
    void PlaySoundByIdx(SoundIdx idx);
    ZunResult PlayBGM(bool isLooping);
    void StopBGM();
    void FadeOut(float seconds);

    ZunResult LoadWav(const char *path);
    ZunResult LoadPos(const char *path);

    void BackgroundMusicPlayerThread();
    void MixAudio(uint32_t samples);

    SoundData soundBuffers[128];
    std::mutex soundBufMutex;
    uint32_t audioDev; /* Placeholder - SDL_AudioDeviceID replacement */
    std::thread backgroundMusicThreadHandle;
    std::atomic_bool terminateFlag;
    int32_t soundBuffersToPlay[3];
    MusicStream backgroundMusic;
    bool isLooping;
};

extern SoundPlayer g_SoundPlayer;
