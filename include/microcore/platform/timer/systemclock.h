
#pragma once

#include <cstdint>

class SystemClock
{
public:

    static void tickMillis()
    {
        ++_systemClockMillis;
    }

    static uint32_t millis()
    {
        return _systemClockMillis;
    }
    
    static uint32_t now()
    {
        return millis();
    }

    static uint32_t getDeltaTimeMillis(uint32_t startTimeMillis) {
        return millis() - startTimeMillis;
    }

    static void delayMillis(uint32_t timeoutMillis) {
        auto startTimeMillis = millis();
        while (true) {
            auto deltaTimeMillis = getDeltaTimeMillis(startTimeMillis);
            if (deltaTimeMillis >= timeoutMillis) {
                break;
            }
        }
    }

    static bool isDelayFinished(uint32_t timeoutMillis, uint32_t startTimeMillis) {
        auto deltaTimeMillis = getDeltaTimeMillis(startTimeMillis);
        if (deltaTimeMillis >= timeoutMillis) {
            return true;
        } else {
            return false;
        }
    }

private:

    inline static volatile uint32_t _systemClockMillis = 0;
};