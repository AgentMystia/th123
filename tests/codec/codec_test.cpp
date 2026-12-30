// Build a silent stream in the test directory. No audio assets or device.
#include "vorbis/vorbisfile.h"
#include "sound/stream_source.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

namespace {

enum { kRate = 8192, kBlock = 256, kFrames = 1024 };

TH123_SIZE(OggVorbis_File, 0x2d0);
TH123_SIZE(ov_callbacks, sizeof(StreamCallbacks));
TH123_OFFSET(vorbis_info, channels, offsetof(StreamInfo, channels));
TH123_OFFSET(vorbis_info, rate, offsetof(StreamInfo, rate));

// Pack fields in the bit order expected by Vorbis I. Each packet is copied
// into the Ogg stream before its temporary bit buffer is released.
class Packet {
public:
    Packet() { oggpack_writeinit(&bits); }
    ~Packet() { oggpack_writeclear(&bits); }

    void Put(unsigned long value, int width) { oggpack_write(&bits, value, width); }

    void Header(int type) {
        Put(type, 8);
        for (const char* p = "vorbis"; *p; ++p)
            Put(*p, 8);
    }

    void Submit(ogg_stream_state& stream, int number, int position, bool last) {
        ogg_packet packet = {};
        packet.packet = oggpack_get_buffer(&bits);
        packet.bytes = oggpack_bytes(&bits);
        packet.b_o_s = number == 0;
        packet.e_o_s = last;
        packet.granulepos = position;
        packet.packetno = number;
        assert(!ogg_stream_packetin(&stream, &packet));
    }

private:
    oggpack_buffer bits;
};

void Setup(ogg_stream_state& stream) {
    Packet setup;
    setup.Header(5);
    // One scalar codebook with two one-bit entries and no lookup table.
    setup.Put(0, 8);
    setup.Put(0x564342, 24);
    setup.Put(1, 16);
    setup.Put(2, 24);
    setup.Put(0, 2);
    setup.Put(0, 5);
    setup.Put(0, 5);
    setup.Put(0, 4);
    // One unused time transform. Floor type 1 has no extra partitions.
    setup.Put(0, 6);
    setup.Put(0, 16);
    setup.Put(0, 6);
    setup.Put(1, 16);
    setup.Put(0, 5);
    setup.Put(0, 2);
    setup.Put(7, 4);
    // Residue type 0, one classification and no cascaded books.
    setup.Put(0, 6);
    setup.Put(0, 16);
    setup.Put(0, 24);
    setup.Put(kBlock / 2, 24);
    setup.Put(0, 24);
    setup.Put(0, 6);
    setup.Put(0, 8);
    setup.Put(0, 4);
    // One map, one submap, no channel coupling.
    setup.Put(0, 6);
    setup.Put(0, 16);
    setup.Put(0, 4);
    setup.Put(0, 24);
    // One short-block mode, then the header framing bit.
    setup.Put(0, 6);
    setup.Put(0, 1);
    setup.Put(0, 16);
    setup.Put(0, 16);
    setup.Put(0, 8);
    setup.Put(1, 1);
    setup.Submit(stream, 2, 0, false);
}

void WritePages(FILE* file, ogg_stream_state& stream) {
    ogg_page page;
    while (ogg_stream_flush(&stream, &page)) {
        assert(fwrite(page.header, page.header_len, 1, file) == 1);
        assert(fwrite(page.body, page.body_len, 1, file) == 1);
    }
}

void WriteSilence(const char* name, int channels) {
    FILE* file = 0;
    assert(!fopen_s(&file, name, "wb"));
    ogg_stream_state stream;
    assert(!ogg_stream_init(&stream, 123));

    Packet info;
    info.Header(1);
    info.Put(0, 32);
    info.Put(channels, 8);
    info.Put(kRate, 32);
    info.Put(0, 32);
    info.Put(0, 32);
    info.Put(0, 32);
    info.Put(8, 4);
    info.Put(8, 4);
    info.Put(1, 1);
    info.Submit(stream, 0, 0, false);
    WritePages(file, stream);

    Packet comment;
    comment.Header(3);
    comment.Put(0, 32);
    comment.Put(0, 32);
    comment.Put(1, 1);
    comment.Submit(stream, 1, 0, false);
    Setup(stream);
    WritePages(file, stream);

    // First block primes the overlap. Each channel's unused floor signals
    // silence. Give each block a separate page for sample-accurate seeks.
    int packet = 3;
    for (int position = 0; position <= kFrames; position += kBlock / 2) {
        Packet audio;
        audio.Put(0, 1 + channels);
        audio.Submit(stream, packet++, position, position == kFrames);
        WritePages(file, stream);
    }
    assert(!ogg_stream_clear(&stream));
    assert(!fclose(file));
}

// Use the unconsumed part of a decoded block to check conversion of
// signed half steps, clipping and interleaving without an encoder.
void CheckRounding(OggVorbis_File& decoder, int channels) {
    const float units[] = {-32769, -2.5f, -1.5f, -0.5f, 0.5f, 1.5f, 2.5f, 32768};
    const short rounded[] = {-32768, -2, -2, 0, 0, 2, 2, 32767};
    const int samples = sizeof(units) / sizeof(*units);
    short output[2 * samples];
    int section;
    int frame = 2 * channels;
    assert(ov_read(&decoder, reinterpret_cast<char*>(output), frame, 0, 2, 1, &section) == frame);
    float** pcm = 0;
    assert(vorbis_synthesis_pcmout(&decoder.vd, &pcm) >= samples);
    for (int i = 0; i < samples; ++i) {
        pcm[0][i] = units[i] / 32768;
        if (channels == 2)
            pcm[1][i] = units[samples - 1 - i] / 32768;
    }
    int bytes = samples * frame;
    assert(ov_read(&decoder, reinterpret_cast<char*>(output), bytes, 0, 2, 1, &section) == bytes);
    for (int i = 0; i < samples; ++i) {
        assert(output[i * channels] == rounded[i]);
        if (channels == 2)
            assert(output[i * channels + 1] == rounded[samples - 1 - i]);
    }
}

void CheckSilence(int channels) {
    const char* name = "silence.ogg";
    WriteSilence(name, channels);
    FILE* file = 0;
    assert(!fopen_s(&file, name, "rb"));
    OggVorbis_File decoder;
    assert(!ov_open(file, &decoder, 0, 0));
    assert(ov_seekable(&decoder));
    assert(ov_info(&decoder, -1)->channels == channels);
    assert(ov_info(&decoder, -1)->rate == kRate);
    assert(ov_pcm_total(&decoder, -1) == kFrames);
    assert(ov_time_total(&decoder, -1) == 0.125);

    char buffer[146];
    int section = -1;
    int bytes = 0;
    for (;;) {
        memset(buffer, 0x55, sizeof(buffer));
        long count = ov_read(&decoder, buffer, sizeof(buffer) - 1, 0, 2, 1, &section);
        assert(count >= 0 && count < sizeof(buffer) && buffer[count] == 0x55);
        if (!count)
            break;
        assert(count % (2 * channels) == 0 && section == 0);
        for (int i = 0; i < count; ++i)
            assert(buffer[i] == 0);
        bytes += count;
    }
    assert(bytes == kFrames * channels * 2);
    assert(ov_time_tell(&decoder) == 0.125);
    assert(!ov_time_seek(&decoder, 0.0625));
    assert(ov_pcm_tell(&decoder) == kFrames / 2);
    assert(ov_time_tell(&decoder) == 0.0625);
    long count = ov_read(&decoder, buffer, 32, 0, 1, 0, &section);
    assert(count == 32);
    for (int i = 0; i < count; ++i)
        assert(static_cast<unsigned char>(buffer[i]) == 128);
    assert(!ov_time_seek(&decoder, 0));
    assert(ov_pcm_tell(&decoder) == 0);
    CheckRounding(decoder, channels);
    assert(!ov_clear(&decoder));
    assert(!remove(name));
}

} // namespace

int main() {
    CheckSilence(1);
    CheckSilence(2);
    return 0;
}
