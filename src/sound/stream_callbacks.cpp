#include "sound/stream_source.h"

#include <cstdio>

// The decoder sees a stream starting at offset, even when the underlying
// reader contains a prefix. The reader reports bytes, including short reads.
namespace SoundStream {

size_t StreamRead(void* buffer, size_t size, size_t count, void* context) {
    StreamSource* source = static_cast<StreamSource*>(context);
    source->reader->Read(buffer, size * count);
    return source->reader->GetReadSize();
}

int StreamSeek(void* context, __int64 offset, int origin) {
    StreamSource* source = static_cast<StreamSource*>(context);
    DWORD method;
    LONG position;
    switch (origin) {
    case SEEK_END:
        method = FILE_BEGIN;
        position = source->offset + source->size + static_cast<LONG>(offset);
        break;
    case SEEK_CUR:
        position = static_cast<LONG>(offset);
        method = FILE_CURRENT;
        break;
    case SEEK_SET:
        method = FILE_BEGIN;
        position = source->offset + static_cast<LONG>(offset);
        break;
    default:
        return -1;
    }
    return source->reader->Seek(position, method) == INVALID_SET_FILE_POINTER ? -1 : 0;
}

int StreamClose(void* context) {
    StreamSource* source = static_cast<StreamSource*>(context);
    delete source->reader;
    source->reader = 0;
    return 0;
}

long StreamTell(void* context) {
    StreamSource* source = static_cast<StreamSource*>(context);
    return source->reader->Seek(0, FILE_CURRENT) - source->offset;
}

} // namespace SoundStream

StreamCallbacks g_StreamCallbacks = {
    SoundStream::StreamRead, SoundStream::StreamSeek,
    SoundStream::StreamClose, SoundStream::StreamTell,
};
