#include "io/csv.h"
#include "io/file.h"
#include "io/text_resource.h"

#include <assert.h>
#include <string.h>
#include <cstdlib>
#include <new>

// VC8 copies each 127-byte field into its own 128-byte allocation.
// Watch only these buffers while the row-copy test is running. Keeping
// replacement operators out of line also keeps the driver's ordinary STL
// allocator calls independent of the optimizer's private calling conventions.
namespace FieldCopies {
    static bool watching;
    static bool fail;
    static unsigned count;
    static unsigned rejected;
    static unsigned live;
    static void* buffers[6];
}

__declspec(noinline) void* __cdecl operator new(size_t bytes) {
    using namespace FieldCopies;
    const bool field = watching && bytes == 128;
    if (field && fail && count == 4) {
        ++rejected;
        throw std::bad_alloc();
    }
    void* p = std::malloc(bytes ? bytes : 1);
    if (!p)
        throw std::bad_alloc();
    if (field) {
        assert(count < 6);
        buffers[count++] = p;
        ++live;
    }
    return p;
}

__declspec(noinline) void __cdecl operator delete(void* p) {
    using namespace FieldCopies;
    if (watching && p) {
        for (unsigned i = 0; i < count; ++i) {
            if (buffers[i] == p) {
                buffers[i] = 0;
                --live;
                break;
            }
        }
    }
    std::free(p);
}

enum ReadResult { ReadNormally, FailAfterRead, ThrowAfterRead };
static ReadResult result;
struct ReadError {};

// Only the resource provider is substituted. Open ordinary files in the
// test's temporary directory and use the real table and field cursors.
bool __fastcall TextResource::Open(const char* path) {
    CFileReader file(path);
    if (!file.IsOpen())
        return false;
    size = file.GetSize();
    text = new char[size + 1];
    text[size] = 0;
    if (!file.Read(text, size) || file.GetReadSize() != size)
        return false;
    if (result == ThrowAfterRead)
        throw ReadError();
    return result != FailAfterRead;
}

static void WriteTable(const char* contents) {
    CFileWriter out("table.csv");
    const DWORD length = DWORD(strlen(contents));
    assert(out.IsOpen() && out.Write(contents, length) && out.GetWriteSize() == length);
}

static void TestFields() {
    Csv csv;
    std::string text = "old";
    WriteTable("");
    assert(csv.Load("table.csv"));
    assert(csv.ReadInt() == 0);
    csv.ReadString(text);
    assert(text.empty() && !csv.NextRow());

    WriteTable("  -147points,an allocated string,nonnumeric,0010,\r\n99\n");
    assert(csv.Load("table.csv"));
    assert(csv.rows.size() == 2 && csv.row->size() == 5);
    assert(csv.ReadInt() == -147);
    csv.ReadString(text);
    assert(text == "an allocated string");
    assert(csv.ReadInt() == 0 && csv.ReadInt() == 10);
    csv.ReadString(text);
    assert(text.empty());

    // A failed open and an exhausted field cursor both leave the row alone.
    assert(!csv.Load("missing.csv"));
    assert(csv.ReadInt() == 0 && csv.field == csv.row->end());
    text = "old";
    csv.ReadString(text);
    assert(text.empty() && csv.row == csv.rows.begin());
    assert(csv.NextRow() && csv.ReadInt() == 99);
    assert(!csv.NextRow() && !csv.NextRow() && csv.ReadInt() == 0);
}

// A provider can fail after it has supplied a temporary buffer. Neither
// path should start parsing or disturb the cursor of the previous table.
static void TestFailedReload() {
    Csv csv;
    WriteTable("1,2,3\n");
    assert(csv.Load("table.csv") && csv.ReadInt() == 1);
    WriteTable("91,92\n");
    result = FailAfterRead;
    assert(!csv.Load("table.csv") && csv.ReadInt() == 2);
    result = ThrowAfterRead;
    bool caught = false;
    try {
        csv.Load("table.csv");
    } catch (const ReadError&) {
        caught = true;
    }
    assert(caught && csv.ReadInt() == 3);
    result = ReadNormally;
    assert(csv.Load("table.csv") && csv.ReadInt() == 91 && csv.ReadInt() == 92);
}

static void TestSeparators() {
    Csv csv;
    WriteTable("#ignored,99\r\n"
               "1,\"left,right\",\"a\r\nb\"\n"
               "\n"
               "2,last\n"
               "3,unfinished");
    assert(csv.Load("table.csv"));
    assert(csv.rows.size() == 3 && !csv.quoted && !csv.comment);
    assert(csv.row->size() == 4 && csv.ReadInt() == 1);
    std::string text;
    csv.ReadString(text);
    assert(text == "left");
    csv.ReadString(text);
    assert(text == "right");
    csv.ReadString(text);
    assert(text == "a\r\nb");
    assert(csv.NextRow() && csv.row->size() == 1 && csv.ReadInt() == 0);
    assert(csv.NextRow() && csv.ReadInt() == 2);
    assert(!csv.NextRow());

    // A hash discards subsequent characters through LF but leaves fields
    // and the token accumulated so far in place.
    WriteTable("7,pre#ignored\nfix,8\n");
    assert(csv.Load("table.csv") && csv.rows.size() == 1);
    assert(csv.ReadInt() == 7);
    csv.ReadString(text);
    assert(text == "prefix" && csv.ReadInt() == 8);

    // Incomplete input is discarded. The next load resets both flags.
    WriteTable("9,\"#unfinished\n");
    assert(csv.Load("table.csv") && csv.rows.empty() && csv.quoted && csv.comment);
    WriteTable("42\n");
    assert(csv.Load("table.csv") && csv.ReadInt() == 42 && !csv.quoted && !csv.comment);
}

// Cross both deque map boundaries and the short string limit. Every
// committed row owns its fields after the parser clears the working row.
static void TestGrowth() {
    std::string table;
    for (int i = 0; i < 20; ++i) {
        for (int j = 0; j < 18; ++j) {
            table += std::string(14 + j, char('A' + i));
            table += ',';
        }
        table += "\"a\r\nb\",\x82\xa0,\n";
    }
    WriteTable(table.c_str());
    Csv csv;
    assert(csv.Load("table.csv") && csv.rows.size() == 20);
    for (int i = 0; i < 20; ++i) {
        assert(csv.row->size() == 21);
        std::string field;
        for (int j = 0; j < 18; ++j) {
            csv.ReadString(field);
            assert(field == std::string(14 + j, char('A' + i)));
        }
        csv.ReadString(field);
        assert(field == "a\r\nb");
        csv.ReadString(field);
        assert(field == "\x82\xa0");
        csv.ReadString(field);
        assert(field.empty() && csv.field == csv.row->end());
        assert(csv.NextRow() == (i != 19));
    }

    WriteTable("5\n");
    assert(csv.Load("table.csv") && csv.rows.size() == 1);
    assert(csv.ReadInt() == 5 && !csv.NextRow());
}

// The parser copies the temporary row into the outer deque. Its copy
// constructor uses range insertion, which must unwind a partially built row.
static void TestRowCopy() {
    using namespace FieldCopies;
    char row[385];
    for (unsigned i = 0; i < 3; ++i) {
        memset(row + 128 * i, 'a' + i, 127);
        row[128 * i + 127] = i == 2 ? '\n' : ',';
    }
    row[384] = 0;
    WriteTable(row);

    Csv csv;
    watching = true;
    fail = true;
    bool caught = false;
    try {
        csv.Load("table.csv");
    } catch (const std::bad_alloc&) {
        caught = true;
    }
    // Three working fields and one inserted copy succeeded. The second
    // copy fails twice because VC8 retries without rounding the capacity.
    assert(caught && count == 4 && rejected == 2 && live == 0);
    assert(csv.rows.empty());

    fail = false;
    count = 0;
    assert(csv.Load("table.csv") && csv.rows.size() == 1);
    assert(count == 6 && live == 3 && csv.row->size() == 3);
    for (unsigned i = 0; i < 3; ++i) {
        const std::string& text = (*csv.row)[i];
        assert(text.size() == 127 && text[0] == 'a' + i && text[126] == 'a' + i);
    }
    WriteTable("7\n");
    assert(csv.Load("table.csv") && csv.ReadInt() == 7 && live == 0);
    watching = false;
}

int main() {
    TestFields();
    TestFailedReload();
    TestSeparators();
    TestGrowth();
    TestRowCopy();
    return 0;
}
