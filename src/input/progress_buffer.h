#pragma once

#include <cstring>

// Progress records are serialized consecutively using their 32-bit game layout.
// The original format assumes complete, well-formed records within this capacity.
class ProgressBuffer {
public:
    enum { kCapacity = 0x80000 };

    ProgressBuffer() : offset(0) {
        data = new unsigned char[kCapacity];
    }

    ~ProgressBuffer() {
        offset = 0;
        delete[] data;
    }

    void WriteBytes(const void* value, unsigned length) {
        std::memcpy(data + offset, value, length);
        offset += length;
    }

    template<class T> void Write(const T& value) {
        WriteBytes(&value, sizeof(value));
    }

    void ReadBytes(void* value, unsigned length) {
        std::memcpy(value, data + offset, length);
        offset += length;
    }

    template<class T> void Read(T& value) {
        ReadBytes(&value, sizeof(value));
    }

    unsigned char* data;
    unsigned offset;

private:
    ProgressBuffer(const ProgressBuffer&);
    ProgressBuffer& operator=(const ProgressBuffer&);
};
