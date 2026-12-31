#pragma once

#include "Supervisor.hpp"
#include <stdint.h>

struct ZunTimer
{
    int32_t previous;
    float subFrame;
    int32_t current;

    ZunTimer()
    {
        this->Initialize();
    }

    bool operator==(int32_t time) const
    {
        return this->current == time;
    }

    bool operator>=(int32_t time) const
    {
        return this->current >= time;
    }

    bool operator>(int32_t time) const
    {
        return this->current > time;
    }

    bool operator<(int32_t time) const
    {
        return this->current < time;
    }

    bool operator<=(int32_t time) const
    {
        return this->current <= time;
    }

    void Initialize();
    void Increment(int32_t value);
    void Decrement(int32_t value);
    int32_t NextTick();

    void IncrementInline(int32_t value)
    {
        this->Increment(value);
    }

    void InitializeForPopup()
    {
        this->current = 0;
        this->subFrame = 0;
        this->previous = -999;
    }

    void SetCurrent(int32_t value)
    {
        this->current = value;
        this->subFrame = 0;
        this->previous = -999;
    }

    void Tick()
    {
        this->previous = this->current;
        g_Supervisor.TickTimer(&this->current, &this->subFrame);
    }

    float AsFramesFloat() const
    {
        return this->current + this->subFrame;
    }

    int32_t AsFrames() const
    {
        return this->current;
    }

    bool HasTicked() const
    {
        return this->current != this->previous;
    }
};
