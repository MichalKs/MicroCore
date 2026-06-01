#pragma once

#include <cstddef>
#include <cstring>
#include <functional>
#include "microcore/utils/fifo.h"

// TUart duck-typed interface required by SerialPort:
//
//   void disableIrq()
//   void enableIrq()
//   bool isTxActive() const
//   void startTx()
//   void setTxDrainCallback(std::function<size_t(uint8_t*, size_t)>)
//       -- called by the driver when it needs bytes; returns number of bytes written
//   void setRxByteCallback(std::function<void(uint8_t)>)
//       -- called by the driver for each received byte (typically from ISR)
//
// Frame detection: bytes accumulate in the RX FIFO; a frame is complete when
// the terminator character (default '\r') is received.  Use process() with
// an onFrame callback (Timer-style) or getFrame() for synchronous polling.

template<
    typename TUart,
    size_t TxSize   = 512,
    size_t RxSize   = 64,
    size_t MaxFrame = 64>
class SerialPort {
public:
    enum class FrameResult { GotFrame, NoFrame, Error, TooLarge };

    explicit SerialPort(TUart& uart, char terminator = '\r') :
        _uart(uart),
        _terminator(terminator)
    {
        _uart.setTxDrainCallback([this](uint8_t* buf, size_t maxLen) -> size_t {
            size_t n = 0;
            uint8_t b;
            while (n < maxLen && _txFifo.pop(b))
                buf[n++] = b;
            return n;
        });
        _uart.setRxByteCallback([this](uint8_t b) {
            onByteReceived(b);
        });
    }

    void putChar(char c) {
        _uart.disableIrq();
        _txFifo.push(static_cast<uint8_t>(c));
        if (!_uart.isTxActive())
            _uart.startTx();
        _uart.enableIrq();
    }

    void write(const char* str, size_t len) {
        for (size_t i = 0; i < len; i++)
            putChar(str[i]);
    }

    void write(const char* str) {
        write(str, strlen(str));
    }

    void println(const char* str) {
        write(str);
        putChar('\r');
        putChar('\n');
    }

    void onFrame(std::function<void(const char*, size_t)> cb) {
        _frameCb = std::move(cb);
    }

    // Call from main loop. Fires the onFrame callback for every complete frame.
    void process() {
        while (true) {
            _uart.disableIrq();
            if (_frameCount == 0) {
                _uart.enableIrq();
                return;
            }
            size_t len;
            FrameResult r = extractFrame(_frameBuf, len, MaxFrame);
            _uart.enableIrq();

            if (r == FrameResult::GotFrame && _frameCb)
                _frameCb(_frameBuf, len);
            if (r != FrameResult::GotFrame)
                return;
        }
    }

    // Non-blocking poll. Returns GotFrame and fills buf (null-terminated) on success.
    FrameResult getFrame(char* buf, size_t& len, size_t maxLen) {
        len = 0;
        if (_frameCount == 0)
            return FrameResult::NoFrame;
        _uart.disableIrq();
        FrameResult r = extractFrame(buf, len, maxLen);
        _uart.enableIrq();
        return r;
    }

private:
    void onByteReceived(uint8_t b) {
        _rxFifo.push(b);
        if (static_cast<char>(b) == _terminator)
            ++_frameCount;
    }

    FrameResult extractFrame(char* buf, size_t& len, size_t maxLen) {
        len = 0;
        while (true) {
            if (_rxFifo.isEmpty()) {
                _frameCount = 0;
                len = 0;
                _rxFifo.flush();
                return FrameResult::Error;
            }
            uint8_t b;
            _rxFifo.pop(b);
            if (len >= maxLen) {
                _frameCount = 0;
                len = 0;
                _rxFifo.flush();
                return FrameResult::TooLarge;
            }
            buf[len++] = static_cast<char>(b);
            if (static_cast<char>(b) == _terminator) {
                --len;
                buf[len] = '\0';
                --_frameCount;
                return FrameResult::GotFrame;
            }
        }
    }

    TUart& _uart;
    char   _terminator;
    Fifo<TxSize> _txFifo;
    Fifo<RxSize> _rxFifo;
    volatile int _frameCount {};
    std::function<void(const char*, size_t)> _frameCb;
    char _frameBuf[MaxFrame] {};
};
