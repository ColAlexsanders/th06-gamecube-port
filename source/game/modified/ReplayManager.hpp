#pragma once

#include "Chain.hpp"
#include "ChainPriorities.hpp"
#include "ReplayData.hpp"
#include <stdint.h>

struct ReplayManager
{
    static ZunResult RegisterChain(int32_t isDemo, const char *replayFile);
    static ChainCallbackResult OnUpdate(ReplayManager *mgr);
    static ChainCallbackResult OnUpdateDemoHighPrio(ReplayManager *mgr);
    static ChainCallbackResult OnUpdateDemoLowPrio(ReplayManager *mgr);
    static ChainCallbackResult OnDraw(ReplayManager *mgr);
    static ZunResult AddedCallback(ReplayManager *mgr);
    static ZunResult AddedCallbackDemo(ReplayManager *mgr);
    static ZunResult DeletedCallback(ReplayManager *mgr);
    static void StopRecording();
    static void SaveReplay(const char *replay_path, char *param_2);
    static ZunResult ValidateReplayData(const ReplayHeader *data, int32_t fileSize);

    ReplayManager()
    {
    }

    int32_t IsDemo() const
    {
        return this->isDemo;
    }

    int32_t frameId;
    ReplayData *replayData;
    int32_t isDemo;
    const char *replayFile;
    uint8_t unk10[52];
    uint16_t unk44;
    ReplayDataInput *replayInputs;
    const ReplayDataInput *replayInputStageBookmarks[7];
    ChainElem *calcChain;
    ChainElem *drawChain;
    ChainElem *calcChainDemoHighPrio;
};
