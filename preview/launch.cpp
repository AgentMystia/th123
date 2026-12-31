// This translation unit belongs exclusively to the development executable.
// None of its functions participate in retail comparison or LINK evidence.
#include "core/math.h"
#include "core/random.h"
#include "framework/asset_mode.h"
#include "io/archive.h"
#include "io/file.h"
#include "io/package_file.h"
#include "io/text_resource.h"

#include <cstring>

namespace {

// Avoid std::vector<unsigned char> here: framework_ltcg.obj defines private
// LTCG-optimized methods for that specialization.
struct PreviewBuffer {
    unsigned char data[256];
    DWORD size;

    PreviewBuffer() : size(0) {}
    void Clear() { size = 0; }
    void Push(unsigned char value) {
        if (size < sizeof(data))
            data[size++] = value;
    }
    void Append(const void* bytes, DWORD count) {
        if (size + count <= sizeof(data)) {
            std::memcpy(data + size, bytes, count);
            size += count;
        }
    }
};

void AppendU32(PreviewBuffer& out, DWORD value) {
    out.Push(static_cast<unsigned char>(value & 0xff));
    out.Push(static_cast<unsigned char>((value >> 8) & 0xff));
    out.Push(static_cast<unsigned char>((value >> 16) & 0xff));
    out.Push(static_cast<unsigned char>((value >> 24) & 0xff));
}

void AppendEntry(PreviewBuffer& table, DWORD origin, DWORD length, const char* name) {
    const unsigned char name_length = static_cast<unsigned char>(std::strlen(name));
    AppendU32(table, origin);
    AppendU32(table, length);
    table.Push(name_length);
    table.Append(name, name_length);
}

void AppendConvertedPayload(PreviewBuffer& payload, DWORD origin, const char* text) {
    const unsigned char tag = static_cast<unsigned char>((origin >> 1) | 0x23);
    unsigned char key = 0x8b;
    unsigned char step = 0x71;
    const size_t length = std::strlen(text);
    for (size_t i = 0; i < length; ++i) {
        const unsigned char converted = static_cast<unsigned char>(text[i]) ^ key;
        payload.Push(converted ^ tag);
        key = static_cast<unsigned char>(key + step);
        step = static_cast<unsigned char>(step + 0x95);
    }
}

bool CheckArchiveAndConvertedText() {
    const char archive_path[] = "preview_selftest.dat";
    const char script_name[] = "data/preview.cv0";
    const char table_name[] = "data/preview.cv1";
    const char script_text[] = "ok\r\n";
    const char table_text[] = "12,34\n";
    const DWORD script_len = static_cast<DWORD>(std::strlen(script_text));
    const DWORD table_len = static_cast<DWORD>(std::strlen(table_text));

    PreviewBuffer table;
    AppendEntry(table, 0, script_len, script_name);
    AppendEntry(table, 0, table_len, table_name);
    const DWORD header_size = 2 + 4;
    const DWORD script_origin = header_size + table.size;
    const DWORD table_origin = script_origin + script_len;
    table.Clear();
    AppendEntry(table, script_origin, script_len, script_name);
    AppendEntry(table, table_origin, table_len, table_name);

    const DWORD table_size = table.size;
    SeedRandom(table_size + 6);
    for (DWORD i = 0; i < table_size; ++i)
        table.data[i] ^= static_cast<unsigned char>(RandomU32());
    unsigned char key = 0xc5;
    unsigned char step = 0x83;
    for (DWORD i = 0; i < table_size; ++i) {
        table.data[i] ^= key;
        key = static_cast<unsigned char>(key + step);
        step = static_cast<unsigned char>(step + 0x53);
    }

    PreviewBuffer payload;
    AppendConvertedPayload(payload, script_origin, script_text);
    AppendConvertedPayload(payload, table_origin, table_text);

    {
        CFileWriter writer(archive_path);
        const unsigned short count = 2;
        if (!writer.IsOpen() || !writer.Write(&count, sizeof(count))
            || !writer.Write(&table_size, sizeof(table_size))
            || !writer.Write(table.data, table_size)
            || !writer.Write(payload.data, payload.size)) {
            DeleteFileA(archive_path);
            return false;
        }
    }

    bool ok = false;
    if (MountArchive(archive_path) && g_PackageCount == 1) {
        g_AssetMode.use_converted = true;
        TextResource script;
        TextResource csv;
        ok = script.Load("data/preview.txt")
            && script.size == script_len
            && std::memcmp(script.text, script_text, script_len) == 0
            && csv.Open("data/preview.csv")
            && csv.size == table_len
            && std::memcmp(csv.text, table_text, table_len) == 0;
        g_AssetMode.use_converted = false;
    }
    g_PackageCount = 0;
    return DeleteFileA(archive_path) != 0 && ok;
}

bool CheckStartup() {
    // Test static initialization, core math/PRNG, DAT archive loading, and cv0/cv1 decoding.
    SeedRandom(5489);
    return !g_PackageCount && RandomU32() == 3499211612U && RandomU32() == 581869302U
        && Sin(90) == 1.0f && Cos(180) == -1.0f && Square(-7) == 49
        && CheckArchiveAndConvertedText();
}

} // namespace

void PreviewShowUsage() {
    MessageBoxA(0,
        "TH123 1.10a / x86 development build\n\n"
        "Place th123a.dat, th123b.dat, and th123c.dat beside th123.exe to launch\n"
        "the game (optional configex123.ini for TH105 legacy archives).\n"
        "It contains no game data. Keep it separate from your installed copy.\n\n"
        "--self-test   Check startup, DAT archives, and converted text.\n"
        "--loose       Launch from a plain data folder beside th123.exe.\n"
        "--help        Show this message.",
        "TH123 | Development build", MB_OK | MB_ICONINFORMATION);
}

// -1 continues with retail DAT archives; -2 continues with loose plain assets.
int PreviewAction(const char* arguments) {
    if (std::strcmp(arguments, "--self-test") == 0) {
        if (!CheckStartup())
            return 1;
        static const char message[] = "TH123 preview: startup checks passed\r\n";
        DWORD written = 0;
        const DWORD size = sizeof(message) - 1;
        // A GUI program may not inherit the console of a Windows shell.
        HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        if (!output || output == INVALID_HANDLE_VALUE) {
            if (!AttachConsole(ATTACH_PARENT_PROCESS))
                return 2;
            output = GetStdHandle(STD_OUTPUT_HANDLE);
        }
        return WriteFile(output, message, size, &written, 0)
            && written == size ? 0 : 2;
    }
    if (std::strcmp(arguments, "--help") == 0 || std::strcmp(arguments, "/?") == 0) {
        PreviewShowUsage();
        return 0;
    }
    if (std::strcmp(arguments, "--loose") == 0)
        return -2;
    return -1;
}
