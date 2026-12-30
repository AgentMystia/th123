#include "../image/image_fixture.h"
#include "io/csv.h"
#include "io/text_resource.h"

#include <cassert>
#include <cstring>

// The resource opener belongs to the image optimization group.
extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9*, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, IDirect3DTexture9**) {
    assert(false);
    return E_NOTIMPL;
}

static const char* expected_path;
static const char* converted_text;
static unsigned int converted_calls;

// Only converted data comes from a fixture. The production code supplies
// both the path and the destination object.
bool TextResource::ReadConverted(const char* path) {
    assert(expected_path && !std::strcmp(path, expected_path));
    ++converted_calls;
    if (!converted_text)
        return false;
    delete[] text;
    size = std::strlen(converted_text);
    text = new char[size + 1];
    std::memcpy(text, converted_text, size + 1);
    return true;
}

static void WriteFileBytes(const char* path, const char* bytes, DWORD length) {
    CFileWriter file(path);
    assert(file.IsOpen());
    assert(file.Write(bytes, length) && file.GetWriteSize() == length);
}

static void CheckPlain() {
    static const char table[] = "27,alpha\n-2,bravo\n";
    static const char script[] = "a\0b\r\n";
    WriteFileBytes("table.csv", table, sizeof(table) - 1);
    WriteFileBytes("line.txt", script, sizeof(script) - 1);
    WriteFileBytes("empty.csv", "", 0);

    TextResource file;
    assert(!file.Load("missing.txt") && !file.text && !file.size);
    assert(file.Open("table.csv"));
    assert(file.size == sizeof(table) - 1 && !std::strcmp(file.text, table));
    char* first = file.text;
    assert(!file.Open("missing.csv"));
    assert(file.text == first && file.size == sizeof(table) - 1);
    assert(file.Load("line.txt"));
    assert(file.size == sizeof(script) - 1 && !std::memcmp(file.text, script, sizeof(script)));
    char* previous = file.text;
    assert(file.Open("empty.csv") && file.size == 0 && file.text == previous);
    assert(!std::memcmp(file.text, script, sizeof(script)));

    Csv csv;
    assert(csv.Load("table.csv") && csv.ReadInt() == 27);
    std::string field;
    csv.ReadString(field);
    assert(field == "alpha" && csv.NextRow() && csv.ReadInt() == -2);
    TextResource empty;
    assert(empty.Open("empty.csv") && empty.size == 0);
#ifdef TH123_MATCH_RETAIL_LAYOUT
    assert(!empty.text);
#else
    assert(empty.text && !empty.text[0]);
    assert(csv.Load("empty.csv") && csv.rows.empty());
#endif
    assert(!converted_calls);

    // Both readers released the handle as soon as the bytes were copied.
    assert(DeleteFileA("table.csv") && DeleteFileA("line.txt") && DeleteFileA("empty.csv"));
}

static void CheckDispatch() {
    g_AssetMode.use_converted = true;
    TextResource file;
    expected_path = "data/test.part.cv0";
    converted_text = "first";
    char path[] = "data/test.part.txt";
    assert(file.Load(path) && !std::strcmp(path, "data/test.part.txt"));
    assert(file.size == 5 && !std::strcmp(file.text, "first"));

    expected_path = "data/test.cv1";
    converted_text = 0;
    assert(!file.Open("data/test.csv"));
    assert(file.size == 5 && !std::strcmp(file.text, "first"));
    converted_text = "8,9\n";
    Csv csv;
    assert(csv.Load("data/test.csv") && csv.ReadInt() == 8 && csv.ReadInt() == 9);

    char long_path[MAX_PATH + 1];
    std::memset(long_path, 'x', MAX_PATH);
    long_path[MAX_PATH] = 0;
    assert(!file.Open("abc") && !file.Load(long_path));
    assert(converted_calls == 3);
}

int main() {
    CheckPlain();
    CheckDispatch();
    return 0;
}
