#include "io/text_resource.h"
#include "io/resource_reader.h"

namespace {

const unsigned char kConvertedXorKey = 0x8b;
const unsigned char kConvertedXorStep = 0x71;
const unsigned char kConvertedXorStepDelta = 0x95;

} // namespace

bool TextResource::ReadConverted(const char* path) {
    ScopedResource stream;
    if (!stream.Open(path))
        return false;

    size = stream.reader->GetSize();
    if (size) {
        if (size == INVALID_FILE_SIZE)
            return false;
        if (text) {
            delete[] text;
            text = 0;
        }
        text = new char[size + 1];
        text[size] = 0;
        const DWORD bytes = size;
        if (!stream.reader->Read(text, bytes) || stream.reader->GetReadSize() != bytes)
            return false;
        unsigned char key = kConvertedXorKey;
        unsigned char step = kConvertedXorStep;
        for (unsigned int i = 0; i < size; ++i) {
            text[i] = static_cast<char>(static_cast<unsigned char>(text[i]) ^ key);
            key = static_cast<unsigned char>(key + step);
            step = static_cast<unsigned char>(step + kConvertedXorStepDelta);
        }
    }
    return true;
}
