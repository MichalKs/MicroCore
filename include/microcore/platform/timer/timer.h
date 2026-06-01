
#pragma once

#include <cstdint>
#include "microcore/utils/commontypes.h"
#include "systemclock.h"


class Timer {

public:

    explicit Timer(Callback timeoutCb, uint32_t timeoutMillis = 0) {
        _timeoutCb = timeoutCb;
        _timeoutMillis = timeoutMillis;
    }

    void start() {
        _isActive = true;
        _startTimeMillis = SystemClock::now();
    }

    void start(uint32_t timeoutMillis) {
        _timeoutMillis = timeoutMillis;
        start();
    }

    void pause() {
        _isActive = false;
    }

    void resume() {
        _isActive = true;
    }

    void stop() {
        _isActive = false;
    }

    void process() {
        if (_isActive && SystemClock::isDelayFinished(_timeoutMillis, _startTimeMillis)) {
            if (_timeoutCb) {
                _timeoutCb();
            }
            start();
        }
    }

    uint32_t timeout() const {
        return _timeoutMillis;
    }

    uint32_t elapsed() const {
        return SystemClock::getDeltaTimeMillis(_startTimeMillis);
    } 

    bool isActive() const {
        return _isActive;
    }

private:
    uint32_t _startTimeMillis {};
    uint32_t _timeoutMillis {};
    bool _isActive {};
    Callback _timeoutCb {};
};