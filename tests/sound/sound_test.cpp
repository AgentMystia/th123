// The C layout lets this test observe SDK calls without opening a playback device.
#include "../image/file_input_fixture.h"
#include "core/sound.h"
#include "sound/manager.h"
#include "sound/settings.h"
#include "stream_fixture.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

void UpdateStreams();

IDirectSound8* g_SoundDevice;
IDirectSoundBuffer* g_Primary;
IDirectSound3DListener8* g_Listener;
SoundManager g_SoundManager;
StreamManager g_Streams;
ResourceHandle g_SystemSounds[128];

namespace {

IDirectSound8 device;
IDirectSound3DListener8 listener;
IDirectSoundBuffer temporary;
IDirectSoundBuffer8 secondary;
IDirectSound3DBuffer spatial;
DSBUFFERDESC descriptor;
// The single device buffer is reused by each simulated voice.
unsigned char output_data[BgmBuffer::kBufferSize];
DWORD play_offset;
DWORD write_offset;
DWORD cursor_step;
bool step_stream;
DWORD last_position;
DWORD status;
LONG volume;
char events[1024];
int count;

void Record(char event) {
    assert(count + 1 < sizeof(events));
    events[count++] = event;
    events[count] = '\0';
}

void Expect(const char* sequence) {
    assert(strcmp(events, sequence) == 0);
    count = 0;
    events[0] = '\0';
}

HRESULT WINAPI CreateBuffer(IDirectSound8* self, LPCDSBUFFERDESC desc, IDirectSoundBuffer** out,
                            IUnknown* outer) {
    assert(self == &device && outer == 0);
    assert(desc->dwSize == sizeof(descriptor));
    descriptor = *desc;
    *out = &temporary;
    Record('C');
    return S_OK;
}

HRESULT WINAPI QueryBuffer(IDirectSoundBuffer* self, REFIID iid, void** out) {
    assert(self == &temporary && iid == IID_IDirectSoundBuffer8);
    *out = &secondary;
    Record('Q');
    return S_OK;
}

HRESULT WINAPI QuerySpatial(IDirectSoundBuffer8* self, REFIID iid, void** out) {
    assert(self == &secondary && iid == IID_IDirectSound3DBuffer8);
    *out = &spatial;
    Record('3');
    return S_OK;
}

HRESULT WINAPI SetMinimum(IDirectSound3DBuffer* self, float distance, DWORD apply) {
    assert(self == &spatial && distance == 3.0f && apply == DS3D_DEFERRED);
    Record('M');
    return S_OK;
}

ULONG WINAPI ReleaseListener(IDirectSound3DListener8* self) {
    assert(self == &listener && g_Primary && g_SoundDevice);
    Record('L');
    return 0;
}

ULONG WINAPI ReleaseDevice(IDirectSound8* self) {
    assert(self == &device && !g_Listener && !g_Primary);
    Record('V');
    return 0;
}

ULONG WINAPI ReleaseTemporary(IDirectSoundBuffer* self) {
    assert(self == &temporary);
    Record('T');
    return 0;
}

ULONG WINAPI ReleaseBuffer(IDirectSoundBuffer8* self) {
    assert(self == &secondary);
    Record('R');
    return 0;
}

ULONG WINAPI ReleaseSpatial(IDirectSound3DBuffer* self) {
    assert(self == &spatial);
    Record('D');
    return 0;
}

HRESULT WINAPI GetStatus(IDirectSoundBuffer8*, DWORD* out) {
    *out = status;
    Record('G');
    return S_OK;
}

HRESULT WINAPI Stop(IDirectSoundBuffer8*) {
    Record('S');
    return S_OK;
}

HRESULT WINAPI Rewind(IDirectSoundBuffer8*, DWORD offset) {
    assert(offset < descriptor.dwBufferBytes);
    last_position = offset;
    Record(offset ? 'J' : '0');
    return S_OK;
}

HRESULT WINAPI Play(IDirectSoundBuffer8*, DWORD reserved, DWORD priority, DWORD flags) {
    assert(reserved == 0 && !priority);
    assert(flags == 0 || flags == DSBPLAY_LOOPING);
    Record(flags ? 'L' : 'P');
    return S_OK;
}

HRESULT WINAPI SetVolume(IDirectSoundBuffer8*, LONG value) {
    volume = value;
    Record('V');
    return S_OK;
}

HRESULT WINAPI GetPosition(IDirectSoundBuffer8*, DWORD* play, DWORD* write) {
    if (step_stream) {
        step_stream = false;
        g_Streams.running = false;
    }
    *play = play_offset;
    play_offset += cursor_step;
    *write = write_offset;
    Record('G');
    return S_OK;
}

HRESULT WINAPI LockBuffer(IDirectSoundBuffer8*, DWORD offset, DWORD bytes, void** first,
                          DWORD* first_size, void** second, DWORD* second_size, DWORD flags) {
    assert(descriptor.dwBufferBytes <= sizeof(output_data));
    if (flags == DSBLOCK_ENTIREBUFFER) {
        assert(!offset);
        if (!bytes) {
            assert(!second && !second_size);
            *first = output_data;
            *first_size = descriptor.dwBufferBytes;
            Record('C');
            return S_OK;
        }
        assert(bytes == descriptor.dwBufferBytes);
    } else {
        assert(!flags && bytes == StreamSource::kBlockSize);
    }
    assert(offset + bytes <= descriptor.dwBufferBytes);
    *first = output_data + offset;
    *first_size = bytes;
    *second = 0;
    *second_size = 0;
    if (bytes == 0x40000 || !flags) {
        // Exercise both copies even though this fake buffer is contiguous.
        *first_size = bytes / 2;
        *second = output_data + offset + *first_size;
        *second_size = bytes - *first_size;
    }
    Record('K');
    return S_OK;
}

HRESULT WINAPI UnlockBuffer(IDirectSoundBuffer8*, void* first, DWORD first_size, void* second,
                            DWORD second_size) {
    assert(first && first_size);
    if (second_size)
        assert(second == static_cast<char*>(first) + first_size);
    Record('U');
    return S_OK;
}

void InstallDevice() {
    static IDirectSound8Vtbl device_methods;
    static IDirectSound3DListenerVtbl listener_methods;
    static IDirectSoundBufferVtbl temporary_methods;
    static IDirectSoundBuffer8Vtbl buffer_methods;
    static IDirectSound3DBufferVtbl spatial_methods;
    device_methods.CreateSoundBuffer = CreateBuffer;
    device_methods.Release = ReleaseDevice;
    listener_methods.Release = ReleaseListener;
    temporary_methods.QueryInterface = QueryBuffer;
    temporary_methods.Release = ReleaseTemporary;
    buffer_methods.QueryInterface = QuerySpatial;
    buffer_methods.GetStatus = GetStatus;
    buffer_methods.Stop = Stop;
    buffer_methods.SetCurrentPosition = Rewind;
    buffer_methods.Play = Play;
    buffer_methods.Lock = LockBuffer;
    buffer_methods.Unlock = UnlockBuffer;
    buffer_methods.GetCurrentPosition = GetPosition;
    buffer_methods.SetVolume = SetVolume;
    buffer_methods.Release = ReleaseBuffer;
    spatial_methods.SetMinDistance = SetMinimum;
    spatial_methods.Release = ReleaseSpatial;
    device.lpVtbl = &device_methods;
    listener.lpVtbl = &listener_methods;
    temporary.lpVtbl = &temporary_methods;
    secondary.lpVtbl = &buffer_methods;
    spatial.lpVtbl = &spatial_methods;
    g_SoundDevice = &device;
}

void TestDeviceShutdown() {
    g_Listener = &listener;
    g_Primary = &temporary;
    ReleaseSoundDevice();
    Expect("LTV");
    assert(!g_Listener && !g_Primary && !g_SoundDevice);
    ReleaseSoundDevice();
    Expect("");
}

void TestBuffers() {
    WAVEFORMATEX format = {};
    {
        CDSBuffer voice;
        assert(!voice.buffer && voice.size == 0);
        assert(voice.Create(&format, 2048));
        assert(descriptor.dwBufferBytes == 2048 && descriptor.lpwfxFormat == &format);
        assert(descriptor.dwFlags == 0x18088);
        Expect("CQT"); // Create, query the new interface, then release the temporary one.
    }
    Expect("R");
    {
        CDS3DBuffer voice;
        assert(!voice.buffer && !voice.spatial);
        assert(voice.Create(&format, 4096));
        assert(descriptor.dwBufferBytes == 4096 && descriptor.lpwfxFormat == &format);
        assert(descriptor.dwFlags == 0x58090);
        Expect("CQT3M");
    }
    Expect("DR"); // Release the spatial interface before the base buffer.
}

void WriteSamples() {
    WAVEFORMATEX pcm = {WAVE_FORMAT_PCM, 1, 44100, 88200, 2, 16, 0};
    const DWORD length = 6;
    CFileWriter sample("voice.cv3");
    assert(sample.IsOpen());
    assert(sample.Write(&pcm, sizeof(pcm)));
    assert(sample.Write(&length, sizeof(length)));
    assert(sample.Write("abcdef", length));

    CFileWriter empty("empty.cv3");
    const DWORD zero = 0;
    assert(empty.IsOpen());
    assert(empty.Write(&pcm, sizeof(pcm)) && empty.Write(&zero, sizeof(zero)));

    CFileWriter other("other.wav");
    assert(other.IsOpen() && other.Write("FORM", 4));

    CFileWriter wave("voice.wav");
    assert(wave.IsOpen());
    DWORD riff_size = 36 + length;
    DWORD format_size = 16;
    assert(wave.Write("RIFF", 4) && wave.Write(&riff_size, 4));
    assert(wave.Write("WAVEfmt ", 8) && wave.Write(&format_size, 4));
    assert(wave.Write(&pcm, format_size));
    assert(wave.Write("data", 4) && wave.Write(&length, 4));
    assert(wave.Write("abcdef", length));
}

void TestWaveSource() {
    CWaveBuffer wave;
    g_AssetMode.use_converted = false;
    assert(!wave.Load("missing.wav") && !wave.data && !wave.size);
    assert(wave.Load("voice.wav"));
    assert(wave.format.wFormatTag == WAVE_FORMAT_PCM && wave.format.nChannels == 1);
    assert(wave.format.nSamplesPerSec == 44100 && wave.format.wBitsPerSample == 16);
    assert(wave.size == 6 && !memcmp(wave.data, "abcdef", 6));

    // The .raw path does not exist. Only converted mode should resolve
    // the request to the .cv3 file and replace the old data.
    wave.data[0] = 'x';
    char* first = wave.data;
    char path[] = "voice.raw";
    assert(!wave.Load(path) && wave.data == first && wave.size == 6);
    assert(!wave.Load("other.wav") && wave.data == first && wave.data[0] == 'x');
    g_AssetMode.use_converted = true;
    assert(wave.Load(path) && !strcmp(path, "voice.raw"));
    assert(wave.format.nBlockAlign == 2 && wave.format.cbSize == 0);
    assert(wave.size == 6 && !memcmp(wave.data, "abcdef", 6));
    assert(!wave.Load("missing.raw"));
    assert(wave.size == 6 && !memcmp(wave.data, "abcdef", 6));
    char* previous = wave.data;
    assert(wave.Load("empty.wav") && !wave.size && wave.data == previous);
}

void TestStreamCallbacks() {
    StreamSource stream;
    stream.reader = new CFileReader("voice.cv3");
    assert(stream.reader->IsOpen());
    stream.offset = sizeof(WAVEFORMATEX) + sizeof(DWORD);
    stream.size = 6;

    const StreamCallbacks& callbacks = g_StreamCallbacks;
    assert(callbacks.seek(&stream, 0, SEEK_SET) == 0);
    assert(callbacks.tell(&stream) == 0);
    char data[8] = {};
    assert(callbacks.read(data, 2, 2, &stream) == 4);
    assert(!memcmp(data, "abcd", 4));
    assert(callbacks.tell(&stream) == 4);
    assert(callbacks.seek(&stream, -3, SEEK_CUR) == 0);
    assert(callbacks.tell(&stream) == 1);
    assert(callbacks.seek(&stream, -2, SEEK_END) == 0);
    assert(callbacks.read(data, 1, sizeof(data), &stream) == 2);
    assert(!memcmp(data, "ef", 2));
    assert(callbacks.read(data, 1, 1, &stream) == 0);
    assert(callbacks.tell(&stream) == 6);

    // Only the low 32 bits of a seek request reach the Win32 reader.
    assert(callbacks.seek(&stream, 0x100000002i64, SEEK_SET) == 0);
    assert(callbacks.tell(&stream) == 2);
    assert(callbacks.seek(&stream, 0, -1) == -1);
    assert(callbacks.tell(&stream) == 2);
    assert(callbacks.seek(&stream, -100, SEEK_CUR) == -1);
    assert(callbacks.close(&stream) == 0 && !stream.reader);
    assert(callbacks.close(&stream) == 0);
}

void TestPlayback() {
    g_SoundManager.gain = g_SoundManager.master = 1.0f;
    g_AssetMode.use_converted = true;
    ResourceHandle voice_id = g_SoundManager.Load("voice.wav");
    assert(voice_id && g_SoundManager.effects.Lookup(voice_id));
    assert(descriptor.dwBufferBytes == 6 && !memcmp(output_data, "abcdef", 6));
    Expect("CQTKUV");
    g_SystemSounds[127] = voice_id;
    PlaySystemSound(0);
    PlaySystemSound(128);
    PlaySystemSound(~0U);
    Expect("");
    status = 0;
    PlaySystemSound(127);
    Expect("G0P");
    status = DSBSTATUS_PLAYING;
    PlaySystemSound(127);
    Expect("GS0P");

    assert(VolumeLevel(2.0f) == DSBVOLUME_MAX && VolumeLevel(1.0f) == 0);
    assert(VolumeLevel(0.1f) == -3322 && VolumeLevel(0.00001f) == DSBVOLUME_MIN);
    g_SoundManager.gain = 1.0f;
    g_SoundManager.SetVolume(1.5f);
    assert(g_SoundManager.master == 1.0f);
    g_SoundManager.SetVolume(g_SystemSounds[127], 0.002f);
    assert(volume == DSBVOLUME_MIN);
    g_SoundManager.SetVolume(g_SystemSounds[127], 0.1f);
    assert(volume == -3322);
    Expect("VV");

    g_SystemSounds[0] = g_SystemSounds[127];
    SetSoundVolume(100);
    assert(g_SoundManager.master == 0.75f && volume == VolumeLevel(0.75f));
    Expect("VV");
    SetSoundVolume(0);
    assert(g_SoundManager.master == 0.0f && volume == DSBVOLUME_MIN);
    Expect("VV");
    g_SystemSounds[0] = 0;

    g_SoundManager.channels[0].buffer = &secondary;
    g_SoundManager.spatial_channels[31].buffer = &secondary;
    g_SoundManager.SetVolume(-1.0f);
    assert(g_SoundManager.master == 0.0f && volume == DSBVOLUME_MIN);
    Expect("VV");
    g_SoundManager.channels[0].buffer = 0;
    g_SoundManager.spatial_channels[31].buffer = 0;
    g_SystemSounds[127] = 0;
    assert(g_SoundManager.Release(voice_id));
    assert(!g_SoundManager.Release(voice_id));
    assert(!g_SoundManager.Release(0));
    assert(!g_SoundManager.effects.Lookup(voice_id));
}

void TestWaveReuse() {
    g_AssetMode.use_converted = false;
    assert(!g_SoundManager.Load("missing.wav"));
    Expect("");
    ResourceHandle id = g_SoundManager.Load("voice.wav");
    assert(id.parts.index == 0 && id.parts.generation == 3);
    assert(descriptor.dwBufferBytes == 6 && !memcmp(output_data, "abcdef", 6));
    Expect("CQTKUV");
    CHandleManager<CDSBuffer*>& voices = g_SoundManager.effects;
    CDSBuffer** first = voices.Lookup(id);
    ResourceHandle second = g_SoundManager.Load("voice.wav");
    CDSBuffer** slot = voices.Lookup(second);
    assert(slot && slot != first && voices.Lookup(id) == first);
    Expect("CQTKUV");
    assert(g_SoundManager.Release(id) && g_SoundManager.Release(second));
    Expect("RR");

    // The most recently released slot is reused first with a new generation.
    voices.generation = 0xffff;
    ResourceHandle reused = g_SoundManager.Load("voice.wav");
    assert(reused.parts.index == second.parts.index && reused.parts.generation == 1);
    assert(voices.Lookup(reused) == slot && !voices.Lookup(second));
    assert(!g_SoundManager.Release(second));
    Expect("CQTKUV");
    assert(g_SoundManager.Release(reused));
    Expect("R");
}

void TestChannels() {
    memset(output_data, 0x77, 0x40000);
    assert(g_SoundManager.Initialize());
    assert(g_SoundManager.master == 1.0f && g_SoundManager.gain == 1.0f);
    assert(count == 32 * 12);
    for (int i = 0; i < 32; ++i) {
        assert(!memcmp(events + i * 12, "CQTKUCQT3MKU", 12));
        assert(g_SoundManager.channels[i].size == 0x40000);
        assert(g_SoundManager.spatial_channels[i].spatial == &spatial);
    }
    for (int i = 0; i < 0x40000; ++i)
        assert(!output_data[i]);
    count = 0;
    g_SoundManager.Shutdown();
    assert(count == 32 * 3);
    for (int i = 0; i < 32; ++i) {
        assert(!memcmp(events + i * 3, "RDR", 3));
        assert(!g_SoundManager.channels[i].buffer);
        assert(!g_SoundManager.spatial_channels[i].spatial);
        assert(!g_SoundManager.spatial_channels[i].buffer);
    }
    count = 0;
    events[0] = 0;
}

void CheckStopped() {
    assert(!g_Streams.running && !g_Streams.tick && !g_Streams.wake);
    assert(!g_Streams.updater.handle && !g_Streams.loader.handle);
    assert(g_Streams.pending.empty() && g_Streams.active.empty() && g_Streams.retired.empty());
    assert(g_Streams.buffers.free_slots.size() == g_Streams.buffers.entries.size());
    for (size_t i = 0; i < g_Streams.buffers.generations.size(); ++i)
        assert(!g_Streams.buffers.generations[i]);
    assert(decoder_fixture::opened == decoder_fixture::closed);
}

void TestWorkers() {
    using namespace decoder_fixture;
    Begin(3);
    entered = CreateEventA(0, FALSE, FALSE, 0);
    assert(entered);
    g_Streams.Initialize();
    DWORD loader = g_Streams.loader.id;
    assert(g_Streams.updater.id && loader && loader != g_Streams.updater.id);
    ResourceHandle id = g_Streams.Allocate();
    assert(g_Streams.Open(id, "voice.wav", true, 1.0f));
    assert(WaitForSingleObject(entered, 5000) == WAIT_OBJECT_0);
    g_Streams.Shutdown();
    assert(opener == loader && opened == 1 && reads == 2);
    CheckStopped();
    CloseHandle(entered);
    entered = 0;
    count = 0;
    events[0] = 0;
}

// Once the workers have joined, probe queue transitions on the calling thread.
void TestStreamControls() {
    using namespace decoder_fixture;
    Begin(4371);
    memset(output_data, 0x77, sizeof(output_data));
    ResourceHandle id = g_Streams.Allocate();
    assert(id.parts.index == 0 && id.parts.generation == 2);
    assert(g_Streams.Open(id, "voice.wav", false, 0.5f));
    assert(g_Streams.active.size() == 1 && g_Streams.active.front() == id);
    assert(opener == GetCurrentThreadId() && reads == 3 && !seeks);
    BgmBuffer* buffer = g_Streams.buffers.entries[id.parts.index];
    assert(buffer->loaded && buffer->end_offset == 4371);
    assert(buffer->write_offset == StreamSource::kBlockSize);
    assert(buffer->source.format.nBlockAlign == 4);
    assert(buffer->source.format.nAvgBytesPerSec == 176400);
    assert(volume == VolumeLevel(0.5f));
    Expect("CQTCUV0GKU");
    for (int i = 0; i < StreamSource::kBlockSize; ++i)
        assert(output_data[i] == (i < 4371 ? 0x5a : 0));
    // The initial clear locks the whole buffer but writes zero bytes.
    assert(output_data[StreamSource::kBlockSize] == 0x77);

    g_Streams.Play(id, 0);
    assert(buffer->state == BgmBuffer::kPlaying && !buffer->play_time);
    status = DSBSTATUS_PLAYING;
    g_Streams.Stop(id);
    assert(buffer->state == BgmBuffer::kStopped);
    Expect("LGS");
    g_Streams.SetVolume(-0.5f);
    assert(g_Streams.master == 0.0f && volume == DSBVOLUME_MIN);
    g_Streams.SetVolume(2.0f);
    assert(g_Streams.master == 1.0f && volume == VolumeLevel(0.5f));
    g_Streams.FadeTo(id, 0, 0, 0.002f);
    assert(buffer->level == 0.002f && volume == DSBVOLUME_MIN);
    Expect("VVV");
    g_Streams.FadeOut(id, 1200, 500, true);
    assert(buffer->initial == 0.002f && buffer->target == 0.0f);
    assert(buffer->fade_duration == 1200 && buffer->release_after_fade);

    g_Streams.Shutdown();
    CheckStopped();
    Expect("R");
    g_Streams.Stop(id);
    g_Streams.Play(id, 0);
    g_Streams.FadeTo(id, 0, 0, 1.0f);
    Expect("");
}

// Drive one pass on the calling thread. The position callback clears the
// loop flag while the worker still owns the active queue's lock.
void StepStream() {
    assert(!g_Streams.running && g_Streams.active.size() == 1);
    const ResourceHandle id = g_Streams.active.front();
    assert(g_Streams.buffers.entries[id.parts.index]->loaded);
    step_stream = g_Streams.running = true;
    assert(SetEvent(g_Streams.tick));
    UpdateStreams();
    assert(!step_stream && !g_Streams.running);
}

void TestStreamUpdate() {
    using namespace decoder_fixture;
    const DWORD block = StreamSource::kBlockSize;
    g_Streams.tick = CreateEventA(0, FALSE, FALSE, 0);
    g_Streams.wake = CreateEventA(0, FALSE, FALSE, 0);
    assert(g_Streams.tick && g_Streams.wake);
    Begin(block + 17);
    ResourceHandle id = g_Streams.Allocate();
    assert(g_Streams.Open(id, "voice.wav", false, 1.0f));
    BgmBuffer* buffer = g_Streams.buffers.entries[id.parts.index];
    assert(buffer->end_offset == ~0u && reads == 8);
    Expect("CQTCUV0GKU");

    // The write window includes its lower edge and excludes the upper one.
    write_offset = block;
    StepStream();
    Expect("G");
    assert(reads == 8 && buffer->write_offset == block);
    write_offset = 0;
    StepStream();
    Expect("GKU");
    assert(reads == 10 && buffer->end_offset == 17);
    assert(buffer->previous_offset == block && buffer->write_offset == 2 * block);
    assert(output_data[block + 16] == 0x5a && output_data[block + 17] == 0);

    // The stop interval is open at both ends. A pending successor keeps
    // the old buffer alive even when playback has passed the last sample.
    play_offset = buffer->end_offset;
    StepStream();
    play_offset = buffer->write_offset;
    StepStream();
    Expect("GG");
    ResourceHandle to = g_Streams.Allocate();
    assert(g_Streams.Open(to, "voice.wav", true, 1.0f));
    assert(WaitForSingleObject(g_Streams.wake, 0) == WAIT_OBJECT_0);
    g_Streams.Sync(to, id);
    assert(buffer->next && buffer->next->previous == buffer);
    status = DSBSTATUS_PLAYING;
    play_offset = buffer->end_offset + 1;
    StepStream();
    Expect("GGS");
    assert(g_Streams.retired.empty() && g_Streams.active.front() == id);
    assert(WaitForSingleObject(g_Streams.wake, 0) == WAIT_TIMEOUT);

    buffer->next->previous = 0;
    buffer->next = 0;
    StepStream();
    Expect("GGS");
    assert(g_Streams.active.empty() && g_Streams.retired.size() == 1);
    assert(g_Streams.retired.front() == id);
    assert(WaitForSingleObject(g_Streams.wake, 0) == WAIT_OBJECT_0);
    assert(reads == 10 && !seeks);
    status = play_offset = 0;
    g_Streams.Shutdown();
    CheckStopped();
    Expect("R");
}

void TestSync() {
    using namespace decoder_fixture;
    const DWORD block = StreamSource::kBlockSize;
    const DWORD ring = BgmBuffer::kBufferSize;
    Begin(block * 2);
    status = 0;
    ResourceHandle from = g_Streams.Allocate();
    ResourceHandle to = g_Streams.Allocate();
    assert(g_Streams.Open(from, "voice.wav", false, 1.0f));
    assert(g_Streams.Open(to, "voice.wav", false, 1.0f));
    BgmBuffer* current = g_Streams.buffers.entries[from.parts.index];
    BgmBuffer* incoming = g_Streams.buffers.entries[to.parts.index];
    Expect("CQTCUV0GKUCQTCUV0GKU");

    // A two-block lead must be rebuilt from the decoder time. The playback
    // cursor can move during that work, so query it again after starting.
    Begin(block * 2);
    seconds = 10.0;
    const double interval = double(block) / current->source.format.nAvgBytesPerSec;
    current->previous_offset = block;
    current->write_offset = block * 2;
    current->next = incoming;
    status = DSBSTATUS_PLAYING;
    play_offset = block / 2;
    cursor_step = 128;
    memset(output_data, 0x77, ring);
    g_Streams.Sync(to, from);
    Expect("GSCUGKUKULGJ");
    assert(incoming->state == BgmBuffer::kPlaying && !current->next);
    assert(incoming->previous_offset == block && incoming->write_offset == block * 2);
    assert(incoming->end_offset == ~0u && reads == 16 && seeks == 1);
    assert(seek_to > 10.0 - 2 * interval - 1e-9 && seek_to < 10.0 - 2 * interval + 1e-9);
    assert(last_position == block / 2 + 128);
    for (DWORD i = 0; i < block * 2; ++i)
        assert(output_data[i] == 0x5a);
    assert(output_data[block * 2] == 0x77);

    // The last write wrapped to zero. A short block is padded, and the end
    // marker uses the preceding write position, with the ring mask applied.
    Begin(511);
    seconds = 2.0;
    status = 0;
    cursor_step = 0;
    play_offset = ring - 64;
    current->previous_offset = ring - block;
    current->write_offset = 0;
    g_Streams.Sync(to, from);
    Expect("GCUGKULGJ");
    assert(last_position == ring - 64 && reads == 2 && seeks == 1);
    assert(incoming->previous_offset == ring - block && !incoming->write_offset);
    assert(incoming->end_offset == ring - block * 2 + 511);
    assert(output_data[ring - block + 510] == 0x5a && !output_data[ring - block + 511]);

    // At the start of a stream, stop rewinding after the first block that
    // crosses time zero. The decoder sees that signed time unchanged.
    Begin(block);
    seconds = interval / 2;
    play_offset = 48;
    current->previous_offset = block;
    current->write_offset = 2 * block;
    g_Streams.Sync(to, from);
    Expect("GCUGKULGJ");
    assert(reads == 8 && seeks == 1 && seek_to < 0 && seek_to > -interval);
    assert(incoming->write_offset == block * 2 && incoming->previous_offset == block);
    play_offset = 0;
    g_Streams.Shutdown();
    CheckStopped();
    Expect("RR");
}

void TestPendingSync() {
    using namespace decoder_fixture;
    Begin(32);
    g_Streams.wake = CreateEventA(0, FALSE, FALSE, 0);
    assert(g_Streams.wake);
    ResourceHandle playing = g_Streams.Allocate();
    assert(g_Streams.Open(playing, "voice.wav", false, 1.0f));
    Expect("CQTCUV0GKU");
    ResourceHandle from = g_Streams.Allocate();
    ResourceHandle to = g_Streams.Allocate();
    assert(g_Streams.Open(from, "voice.wav", true, 1.0f));
    assert(g_Streams.Open(to, "voice.wav", true, 1.0f));
    BgmBuffer* current = g_Streams.buffers.entries[from.parts.index];
    BgmBuffer* incoming = g_Streams.buffers.entries[to.parts.index];
    // A loaded target stops and clears even if the reference is pending.
    Begin(0);
    g_Streams.Sync(playing, from);
    Expect("GCU");
    assert(!reads && !seeks);
    g_Streams.Sync(to, from);
    assert(!incoming->loaded && incoming->state == BgmBuffer::kPlaying);
    assert(incoming->previous == current && current->next == incoming);
    assert(!reads && !seeks);
    g_Streams.Shutdown();
    CheckStopped();
    g_Streams.Sync(to, from);
    Expect("R");
}

void TestStreamFormat() {
    using namespace decoder_fixture;
    Begin(64);
    StreamInfo original = format;
    format.channels = 1;
    format.rate = 22050;
    const int before = opened;
    ResourceHandle id = g_Streams.Allocate();
    assert(g_Streams.Open(id, "voice.wav", false, 1.0f));
    StreamSource& source = g_Streams.buffers.entries[id.parts.index]->source;
    assert(source.reader && source.size == 50 && !source.offset);
    assert(opened == before + 1 && source.info == &format);
    assert(!source.loop_start && !source.loop_end);
    const WAVEFORMATEX& pcm = source.format;
    assert(descriptor.lpwfxFormat == &pcm && pcm.wFormatTag == WAVE_FORMAT_PCM);
    assert(pcm.nChannels == 1 && pcm.nSamplesPerSec == 22050);
    assert(pcm.wBitsPerSample == 16 && pcm.nBlockAlign == 2);
    assert(pcm.nAvgBytesPerSec == 44100 && !pcm.cbSize);
    g_Streams.Shutdown();
    CheckStopped();
    Expect("CQTCUV0GKUR");
    format = original;
}

void CheckLoopMetadata(const char* chunks, DWORD size, double start, double end) {
    using namespace decoder_fixture;
    {
        CFileWriter loop("voice.sfl");
        assert(loop.IsOpen() && loop.Write(chunks, size));
    }
    Begin(StreamSource::kBlockSize);
    seconds = 3.25;
    ResourceHandle id = g_Streams.Allocate();
    assert(g_Streams.Open(id, "voice.wav", false, 1.0f));
    // The metadata reader closes before the stream itself.
    assert(DeleteFileA("voice.sfl"));
    BgmBuffer* buffer = g_Streams.buffers.entries[id.parts.index];
    assert(buffer->source.loop_start == start && buffer->source.loop_end == end);
    assert(reads == 8 && buffer->end_offset == ~0u);
    if (end)
        assert(seeks == 1 && seek_to == 3.25 - end + start);
    else
        assert(!seeks);
    g_Streams.Shutdown();
    CheckStopped();
    Expect("CQTCUV0GKUR");
}

void TestLoopMetadata() {
    char chunks[72] = {};
    unsigned start = 44100, duration = 88200;
    memcpy(chunks, "cue ", 4);
    memcpy(chunks + 16, &start, 4);
    memcpy(chunks + 24, "adtl", 4);

    // Neither an empty file nor a zero duration enables looping.
    CheckLoopMetadata(chunks, 0, 0, 0);
    CheckLoopMetadata(chunks, 48, 0, 0);
    memcpy(chunks + 40, &duration, 4);
    CheckLoopMetadata(chunks, 48, 1.0, 3.0);

    // The last cue wins. Only the first three bytes identify a cue.
    start = 22050;
    memcpy(chunks + 48, "cue!", 4);
    memcpy(chunks + 64, &start, 4);
    CheckLoopMetadata(chunks, sizeof(chunks), 0.5, 2.5);
}

void TestFailedOpen() {
    using namespace decoder_fixture;
    Begin(0);
    open_result = -1;
    g_Streams.wake = CreateEventA(0, FALSE, FALSE, 0);
    assert(g_Streams.wake);
    ResourceHandle failed = g_Streams.Allocate();
    assert(g_Streams.Open(failed, "voice.wav", false, 1.0f));
    assert(g_Streams.retired.size() == 1 && g_Streams.retired.front() == failed);
    assert(WaitForSingleObject(g_Streams.wake, 0) == WAIT_OBJECT_0);
    StreamSource& rejected = g_Streams.buffers.entries[failed.parts.index]->source;
    assert(!rejected.reader && !rejected.size && !reads && !seeks);
    // Missing files fail before the decoder sees any stream.
    opener = 0;
    ResourceHandle missing = g_Streams.Allocate();
    assert(g_Streams.Open(missing, "missing.wav", false, 1.0f));
    assert(g_Streams.retired.size() == 2 && g_Streams.retired.back() == missing);
    assert(!opener && WaitForSingleObject(g_Streams.wake, 0) == WAIT_OBJECT_0);
    ResourceHandle waiting = g_Streams.Allocate();
    assert(g_Streams.Open(waiting, "voice.wav", true, 1.0f));
    assert(g_Streams.pending.size() == 1 && g_Streams.pending.front() == waiting);
    assert(WaitForSingleObject(g_Streams.wake, 0) == WAIT_OBJECT_0);
    ResourceHandle latest = g_Streams.Allocate();
    assert(g_Streams.Open(latest, "second.wav", true, 1.0f));
    assert(g_Streams.pending.size() == 2);
    assert(g_Streams.pending.front() == latest && g_Streams.pending.back() == waiting);
    assert(WaitForSingleObject(g_Streams.wake, 0) == WAIT_OBJECT_0);
    g_Streams.Shutdown();
    CheckStopped();
    Expect("");
}

// Free ends the lifetime of each buffer. Run this last so the real pool
// destructor only encounters live objects at process exit.
void TestStreamSlotReuse() {
    CHandleManagerEx<BgmBuffer>& pool = g_Streams.buffers;
    const size_t slots = pool.entries.size();
    assert(slots >= 2 && pool.free_slots.size() == slots);
    pool.generation = 0xfffe;
    for (size_t i = 0; i < slots; ++i) {
        unsigned int index = pool.free_slots.back();
        BgmBuffer* storage = pool.entries[index];
        ResourceHandle id = g_Streams.Allocate();
        assert(id.parts.index == index && pool.entries[index] == storage);
        assert(id.parts.generation == (i ? i : 0xffff));
        assert(pool.generations[index] == id.parts.generation);
        assert(!storage->loaded && !storage->output.buffer && !storage->source.size);
        assert(storage->state == BgmBuffer::kStopped);
    }
    assert(pool.free_slots.empty() && pool.entries.size() == slots);

    // The generation also skips zero when growing the pool.
    pool.generation = 0xffff;
    ResourceHandle fresh = g_Streams.Allocate();
    assert(fresh.parts.index == slots && fresh.parts.generation == 1);
    assert(pool.entries.size() == slots + 1 && pool.generations.size() == slots + 1);
    assert(pool.generations[slots] == 1 && !pool.entries[slots]->loaded);
}

} // namespace

int main() {
    InstallDevice();
    TestDeviceShutdown();
    InstallDevice();
    TestBuffers();
    WriteSamples();
    TestWaveSource();
    TestStreamCallbacks();
    TestPlayback();
    Expect("R");
    TestWaveReuse();
    TestChannels();
    TestWorkers();
    TestStreamControls();
    TestStreamUpdate();
    TestSync();
    TestPendingSync();
    TestStreamFormat();
    TestLoopMetadata();
    TestFailedOpen();

    TestStreamSlotReuse();
    // The exit callback releases the remaining mock device.
    return 0;
}
