#include <new>
#include "sound/stream_source.h"
#include "sound/decoder.h"

#include <cassert>
#include <cstring>

void StreamSource::Close() {
    if (size) {
        delete reader;
        reader = 0;
        ov_clear(decoder);
        size = 0;
    }
}

// Game loop files store sample positions 16 bytes from the cue and
// associated-data markers. The caller supplies the engine's valid paths
// and matching resource format.
void __stdcall ReadLoopInfo(const char* path, StreamSource* source) {
    char file[MAX_PATH];
    strcpy_s(file, MAX_PATH, path);
    int length = std::strlen(path);
    file[length - 3] = 's';
    file[length - 2] = 'f';
    file[length - 1] = 'l';
    ScopedResource input;
    const bool opened = input.Open(file);
    // The original reads the slot once after Open, before testing its result.
    // Qualify only that load so VC8 keeps it separate from the first GetSize.
    CFileReader* const reader = static_cast<CFileReader* const volatile&>(input.reader);
    if (opened && reader->GetSize()) {
        int size = reader->GetSize();
        char* data = new char[size];
        reader->Read(data, size);

        // The two 32-bit cue fields share one zero-initialized, aligned slot.
        ULARGE_INTEGER cue;
        cue.QuadPart = 0;
        DWORD& start = cue.LowPart;
        DWORD& duration = cue.HighPart;
        for (int i = 0; i < size - 3; ++i) {
            if (data[i] == 'c' && data[i + 1] == 'u' && data[i + 2] == 'e')
                std::memcpy(&start, data + i + 16, sizeof(start));
            else if (data[i] == 'a' && data[i + 1] == 'd' && data[i + 2] == 't' &&
                     data[i + 3] == 'l')
                std::memcpy(&duration, data + i + 16, sizeof(duration));
        }
        if (start > 0 && duration > 0) {
            source->loop_start = static_cast<double>(start) / source->format.nSamplesPerSec;
            source->loop_end = static_cast<double>(start + duration) / source->format.nSamplesPerSec;
        }
        delete[] data;
    }

    // Open keeps no reference to input and the virtual calls receive only
    // the borrowed reader. The local owner still holds it during unwinding.
    // VC8 cannot see this contract across the image and sound groups.
    assert(input.reader == reader);
    __assume(input.reader == reader);
}

bool StreamSource::Open(const char* path) {
    Close();
    if (!ResourceReader::Open(path))
        return false;
    size = reader->GetSize();
    offset = 0;
    if (ov_open_callbacks(this, decoder, 0, 0, g_StreamCallbacks) < 0) {
        delete reader;
        reader = 0;
        size = 0;
        return false;
    }
    info = ov_info(decoder, -1);
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = static_cast<WORD>(info->channels);
    format.nSamplesPerSec = info->rate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = format.nChannels * 16 / 8;
    format.nAvgBytesPerSec = format.nBlockAlign * format.nSamplesPerSec;
    format.cbSize = 0;
    loop_start = loop_end = 0;
    ReadLoopInfo(path, this);
    return true;
}

DWORD StreamSource::Read(char* output) {
    DWORD count = 0;
    do {
        DWORD remaining = kBlockSize - count;
        if (remaining >= 4096)
            remaining = 4096;
        int section;
        int read = ov_read(decoder, output + count, remaining, 0, 2, 1, &section);
        double position = ov_time_tell(decoder);
        if (read == 0) {
            if (loop_end == 0.0) {
                std::memset(output + count, 0, kBlockSize - count);
                return count;
            }
            ov_time_seek(decoder, 0);
        } else if (loop_end > 0.0 && position > loop_end) {
            ov_time_seek(decoder, position - loop_end + loop_start);
        }
        count += read;
    } while (count < kBlockSize);
    return kBlockSize;
}
