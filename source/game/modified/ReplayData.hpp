#pragma once

#include <stdint.h>

struct ReplayDataInput
{
    int32_t frameNum;
    uint16_t inputKey;
    uint16_t padding;
};

struct StageReplayData
{
    int32_t score;
    int16_t randomSeed;
    int16_t pointItemsCollected;
    uint8_t power;
    int8_t livesRemaining;
    int8_t bombsRemaining;
    uint8_t rank;
    int8_t powerItemCountForScore;
    int8_t padding[3];
    ReplayDataInput replayInputs[53998];
};

struct ReplayHeader
{
    char magic[4];
    uint16_t version;
    uint8_t shottypeChara;
    uint8_t difficulty;
    int32_t checksum;
    uint8_t rngValue1;
    uint8_t rngValue2;
    int8_t key;
    int8_t rngValue3;
    char date[9];
    char name[8];
    int32_t score;
    float slowdownRate2;
    float slowdownRate;
    float slowdownRate3;
    uint32_t stageReplayDataOffsets[7];
};

struct ReplayData
{
    ReplayHeader *header;
    StageReplayData *stageReplayData[7];
};
