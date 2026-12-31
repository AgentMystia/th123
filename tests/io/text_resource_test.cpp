#include "../image/file_input_fixture.h"
#include "io/csv.h"
#include "io/text_resource.h"

#include <cassert>
#include <cstring>

static void WriteFileBytes(const char* path, const char* bytes, DWORD length) {
    CFileWriter file(path);
    assert(file.IsOpen());
    if (length)
        assert(file.Write(bytes, length) && file.GetWriteSize() == length);
}

static void WriteConvertedBytes(const char* path, const char* plain, DWORD length) {
    char encoded[256];
    assert(length <= sizeof(encoded));
    unsigned char key = 0x8b;
    unsigned char step = 0x71;
    for (DWORD i = 0; i < length; ++i) {
        encoded[i] = static_cast<char>(static_cast<unsigned char>(plain[i]) ^ key);
        key = static_cast<unsigned char>(key + step);
        step = static_cast<unsigned char>(step + 0x95);
    }
    WriteFileBytes(path, encoded, length);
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

    // Both readers released the handle as soon as the bytes were copied.
    assert(DeleteFileA("table.csv") && DeleteFileA("line.txt") && DeleteFileA("empty.csv"));
}

static void CheckDispatch() {
    g_AssetMode.use_converted = true;
    static const char script[] = "first\0tail\r\n";
    static const char table[] = "8,9\n";
    WriteConvertedBytes("test.part.cv0", script, sizeof(script) - 1);
    WriteConvertedBytes("test.cv1", table, sizeof(table) - 1);
    WriteConvertedBytes("empty.cv1", "", 0);

    TextResource file;
    char path[] = "test.part.txt";
    assert(file.Load(path) && !std::strcmp(path, "test.part.txt"));
    assert(file.size == sizeof(script) - 1 && !std::memcmp(file.text, script, sizeof(script)));

    assert(!file.Open("missing.csv"));
    assert(file.size == sizeof(script) - 1 && !std::memcmp(file.text, script, sizeof(script)));

    Csv csv;
    assert(csv.Load("test.csv") && csv.ReadInt() == 8 && csv.ReadInt() == 9);
    assert(csv.Load("empty.csv") && csv.rows.empty());

    char long_path[MAX_PATH + 1];
    std::memset(long_path, 'x', MAX_PATH);
    long_path[MAX_PATH] = 0;
    assert(!file.Open("abc") && !file.Load(long_path));

    assert(DeleteFileA("test.part.cv0") && DeleteFileA("test.cv1") && DeleteFileA("empty.cv1"));
}

int main() {
    CheckPlain();
    CheckDispatch();
    return 0;
}
