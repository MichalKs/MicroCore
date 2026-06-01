#pragma once

#include <cstddef>
#include <cstdint>

template<size_t N, typename T = uint8_t>
class Fifo {
    static_assert(N > 0, "Fifo capacity must be > 0");
public:
    bool push(T item) {
        if (isFull()) return false;
        _buf[_head] = item;
        if (++_head == N) _head = 0;
        ++_count;
        return true;
    }

    bool pop(T& item) {
        if (isEmpty()) return false;
        item = _buf[_tail];
        if (++_tail == N) _tail = 0;
        --_count;
        return true;
    }

    bool peek(T& item) const {
        if (isEmpty()) return false;
        item = _buf[_tail];
        return true;
    }

    bool isEmpty() const { return _count == 0; }
    bool isFull()  const { return _count == N; }
    size_t count() const { return _count; }
    void flush()         { _head = 0; _tail = 0; _count = 0; }

private:
    T      _buf[N] {};
    size_t _head   {};
    size_t _tail   {};
    size_t _count  {};
};
