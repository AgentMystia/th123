#include "sound/stream_buffer.h"

#include "sound/gain.h"
#include "sound/decoder.h"

#include <cstring>

BgmBuffer::BgmBuffer() {
    level = 1.0f;
    play_time = 0;
    fade_duration = 0;
    fade_start = 0;
    loaded = false;
    release_after_fade = false;
    state = kStopped;
    previous = 0;
    next = 0;
}

BgmBuffer::~BgmBuffer() {
    if (previous)
        previous->next = 0;
    if (output.buffer) {
        output.buffer->Release();
        output.buffer = 0;
    }
    source.Close();
}

void BgmBuffer::Prepare(std::string filename, float gain, float volume) {
    loaded = false;
    path = filename;
    level = volume;
    state = kStopped;
    master = gain;
    release_after_fade = false;
    fade_start = 0;
    target = volume;
    fade_duration = 0;
    initial = volume;
    previous = 0;
}

bool BgmBuffer::Load() {
    if (!source.Open(path.c_str()))
        return false;
    output.Load(0, kBufferSize, &source.format);
    float combined = master * level;
    __declspec(align(8)) LONG setting = BufferVolume(combined);
    output.SetVolume(setting);
    output.Rewind();
    write_offset = previous_offset = 0;
    end_offset = ~0u;
    if (fade_duration)
        fade_start = timeGetTime();
    loaded = true;
    if (state == kPlaying) {
        if (!play_time || timeGetTime() > play_time) {
            play_time = 0;
            if (previous)
                Sync(previous);
            else {
                Update();
                output.PlayLooping();
            }
        }
    } else {
        Update();
    }
    return true;
}

void BgmBuffer::Fade(int duration, int delay, float volume, bool release) {
    if (duration <= 0) {
        level = volume;
        float combined = volume * master;
        __declspec(align(8)) LONG setting = BufferVolume(combined);
        output.SetVolume(setting);
    } else {
        fade_start = timeGetTime() + delay;
        initial = level;
        target = volume;
        fade_duration = duration;
        release_after_fade = release;
    }
}

__forceinline void BgmBuffer::WriteBlock() {
    char block[StreamSource::kBlockSize];
    DWORD size = source.Read(block);
    if (size < sizeof(block))
        end_offset = (previous_offset + size) & (kBufferSize - 1);
    void *first, *second;
    DWORD first_size, second_size;
    output.buffer->Lock(write_offset, sizeof(block), &first, &first_size,
                        &second, &second_size, 0);
    std::memcpy(first, block, first_size);
    if (second)
        std::memcpy(second, block + first_size, second_size);
    output.buffer->Unlock(first, first_size, second, second_size);
    previous_offset = write_offset;
    write_offset = (write_offset + sizeof(block)) & (kBufferSize - 1);
}

// WriteBlock and PlayLooping stay inline. Stop and SetVolume use the
// shared buffer operations.
#pragma inline_depth(0)
bool BgmBuffer::Update() {
    if (!loaded)
        return false;
    DWORD playing, writing;
    output.buffer->GetCurrentPosition(&playing, &writing);
    // The current and preceding writes delimit a window in the ring.
    // Equal offsets denote a full window for the first fill only.
    if (end_offset != ~0u) {
        if (playing > end_offset &&
            playing < write_offset + kBufferSize * (write_offset < previous_offset)) {
            output.Stop();
            // A pending successor still needs this stream for synchronization.
            return next ? false : true;
        }
    } else if (writing >= previous_offset &&
               writing < write_offset + kBufferSize * (write_offset <= previous_offset)) {
        WriteBlock();
    }

    if (play_time) {
        const __declspec(align(8)) DWORD now = timeGetTime();
        if (now > play_time) {
            DWORD status;
            output.buffer->GetStatus(&status);
            if (!(status & DSBSTATUS_PLAYING))
                output.PlayLooping();
            play_time = 0;
            if (fade_start < now)
                fade_start = now;
        } else if (release_after_fade && !next) {
            return true;
        }
    } else if (fade_duration) {
        const __declspec(align(8)) DWORD now = timeGetTime();
        if (now > fade_start) {
            float delta = float(now - fade_start) / fade_duration;
            if (delta >= 1.0f) {
                float result = target;
                level = result;
                float volume = result * master;
                output.SetVolume(BufferVolume(volume));
                if (release_after_fade)
                    return next ? false : true;
                fade_duration = 0;
            } else if (delta > 0.0f) {
                float result = (target - initial) * delta + initial;
                level = result;
                float volume = result * master;
                output.SetVolume(BufferVolume(volume));
            }
        }
    }
    return false;
}
#pragma inline_depth()

void BgmBuffer::Sync(BgmBuffer* other) {
    state = kPlaying;
    if (!loaded) {
        previous = other;
        other->next = this;
        return;
    }
    output.Stop();
    output.Clear();
    if (other->loaded) {
        DWORD playing = other->output.Position();
        double position = ov_time_tell(other->source.decoder);
        previous_offset = other->previous_offset;
        write_offset = other->write_offset;
        end_offset = other->end_offset;
        // Compare the cursors in one unwrapped interval. Seeking backs up
        // by whole decoder blocks, including the block that crosses zero.
        int blocks = 0;
        if (previous_offset < playing)
            previous_offset += kBufferSize;
        if (write_offset < playing)
            write_offset += kBufferSize;
        while (write_offset > playing) {
            previous_offset -= StreamSource::kBlockSize;
            write_offset -= StreamSource::kBlockSize;
            position -= double(StreamSource::kBlockSize) / source.format.nAvgBytesPerSec;
            ++blocks;
            if (position <= 0)
                break;
        }
        // An unsigned subtraction can wrap below zero. The first write
        // uses the preceding offset only to compute the masked end marker.
        if (previous_offset > kBufferSize)
            previous_offset += kBufferSize;
        if (write_offset > kBufferSize)
            write_offset += kBufferSize;
        ov_time_seek(source.decoder, position);
        while (blocks) {
            WriteBlock();
            --blocks;
        }
        output.PlayLooping();
        // The outgoing stream kept playing while we refilled the ring.
        output.SetPosition(other->output.Position());
        other->next = 0;
    }
}
