#include "io/archive.h"
#include "io/file.h"
#include "io/system.h"

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <locale.h>
#include <mbctype.h>
#include <share.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Only the startup adapter is under test. No archive is opened.
static const char* expectedPath;
static int registrationCount;
static bool registrationResult;

bool __fastcall RegisterArchive(const char* path) {
    assert(path == expectedPath);
    ++registrationCount;
    return registrationResult;
}

static void TestArchiveRegistration() {
    char first[] = "example.dat";
    char second[] = "other.dat";
    expectedPath = first;
    registrationResult = true;
    assert(MountArchive(first));
    assert(registrationCount == 1 && strcmp(first, "example.dat") == 0);
    expectedPath = second;
    registrationResult = false;
    assert(!MountArchive(second));
    assert(registrationCount == 2 && strcmp(second, "other.dat") == 0);
    expectedPath = 0;
}

static void TestFile() {
    char path[MAX_PATH];
    assert(GetTempFileNameA(".", "io", 0, path) != 0);
    {
        CFileWriter file(path);
        assert(file.IsOpen());
        CFileReader blocked(path);
        assert(!blocked.IsOpen());
        assert(file.Write("abz", 3));
        assert(file.GetWriteSize() == 3);
        assert(file.Seek(-1, FILE_CURRENT) == 2);
        assert(file.Write("c", 1));
        assert(file.GetWriteSize() == 1);
    }

    {
        CFileReader file(path);
        CFileReader shared(path);
        assert(file.IsOpen() && shared.IsOpen());
        assert(file.GetSize() == 3);
        char buffer[8] = {};
        assert(file.Read(buffer, sizeof(buffer)));
        assert(file.GetReadSize() == 3);
        assert(strcmp(buffer, "abc") == 0);

        assert(file.Read(buffer, 1));
        assert(file.GetReadSize() == 0);
        assert(file.Seek(-1, FILE_END) == 2);
        assert(file.Read(buffer, 1) && buffer[0] == 'c');
        assert(file.Seek(1, FILE_BEGIN) == 1);
        assert(file.Read(buffer, 1) && buffer[0] == 'b');
        assert(shared.Read(buffer, 1) && buffer[0] == 'a');
    }

    {
        CFileWriter truncate(path);
        assert(truncate.IsOpen());
    }
    {
        CFileReader file(path);
        assert(file.IsOpen() && file.GetSize() == 0);
    }
    assert(DeleteFileA(path));
    CFileReader absent(path);
    assert(!absent.IsOpen());
}

static void TestPathBuffers() {
    CSystem local;
    assert(local.app_directory[0] == '\0');
    assert(g_System.app_directory[0] == '\0' && !g_System.window && !g_System.instance);

    char path[32];
    assert(strcpy_s(path, sizeof(path), "save/") == 0);
    assert(strcat_s(path, sizeof(path), "player.pf") == 0);

    char directory[MAX_PATH];
    char filename[MAX_PATH];
    g_System.SplitPath(path, directory, filename);
    assert(!strcmp(directory, "save/") && !strcmp(filename, "player.pf"));

    char stem[7];
    assert(strncpy_s(stem, sizeof(stem), filename, _TRUNCATE) == STRUNCATE);
    assert(!strcmp(stem, "player"));
    assert(memmove_s(path, sizeof(path), path + strlen(directory), strlen(filename) + 1) == 0);
    assert(!strcmp(path, filename));
    assert(memcpy_s(path + strlen(stem), sizeof(path) - strlen(stem), ".txt", 5) == 0);
    assert(!strcmp(path, "player.txt"));
}

static void TestText() {
    for (int value = 0; value < 256; ++value) {
        bool lead = (value >= 0x81 && value <= 0x9f) || (value >= 0xe0 && value <= 0xfe);
        assert(g_System.IsSjisLeadByte(static_cast<unsigned char>(value)) == lead);
    }

    char directory[MAX_PATH];
    char filename[MAX_PATH];
    g_System.SplitPath("C:\\game\\profile\\player.1.pf", directory, filename);
    assert(strcmp(directory, "\\game\\profile\\") == 0);
    assert(strcmp(filename, "player.1.pf") == 0);
    g_System.SplitPath("replay/one.rep", directory, 0);
    assert(strcmp(directory, "replay/") == 0);
    g_System.SplitPath("game", directory, filename);
    assert(directory[0] == '\0' && strcmp(filename, "game") == 0);

    // Exercise only the two early returns. Do not open the host clipboard.
    char unchanged = 'x';
    g_System.ReadClipboardText(0, 5);
    g_System.ReadClipboardText(&unchanged, 0);
    assert(unchanged == 'x');
}

static void TestMultibytePath() {
    // In code page 932 the second byte of this character resembles a separator.
    const int previous = _getmbcp();
    assert(_setmbcp(_MB_CP_SBCS) == 0);
    assert(!_ismbblead(0x83) && !_ismbbtrail(0x5c));
    assert(_mbcasemap['A'] == 'a' && _mbcasemap['a'] == 'A');
    assert(_setmbcp(932) == 0);
    assert(_ismbblead(0x83) && _ismbbtrail(0x5c) && !_ismbblead(0x5c));
    assert((_mbctype['A' + 1] & _SBUP) && (_mbctype['a' + 1] & _SBLOW));
    char directory[MAX_PATH];
    char filename[MAX_PATH];
    g_System.SplitPath("save/\x83\x5c.pf", directory, filename);
    assert(!strcmp(directory, "save/"));
    assert(!strcmp(filename, "\x83\x5c.pf"));
    assert(_setmbcp(previous) == 0);
}

static void TestCharacterConversions() {
    wchar_t value;
    assert(mbtowc(&value, "A", 1) == 1 && value == L'A');
    assert(mbtowc(&value, "", 1) == 0 && value == 0);
    char bytes[4];
    int count;
    assert(wctomb_s(&count, bytes, sizeof(bytes), L'Q') == 0);
    assert(count == 1 && bytes[0] == 'Q');

    // The CP932 trail byte in this file name is also an ASCII backslash.
    _locale_t japanese = _create_locale(LC_CTYPE, ".932");
    assert(japanese);
    assert(_isleadbyte_l(0x83, japanese) && !_isleadbyte_l(0x5c, japanese));
    assert(_mbtowc_l(&value, "\x83\x5c", 2, japanese) == 2 && value == 0x30bd);
    assert(_wctomb_s_l(&count, bytes, sizeof(bytes), value, japanese) == 0);
    assert(count == 2 && !memcmp(bytes, "\x83\x5c", 2));
    // CP932 full-width 'A' and 'a' use the two-byte classification path.
    assert(_isupper_l(0x8260, japanese) && _islower_l(0x8281, japanese));
    assert(_tolower_l(0x8260, japanese) == 0x8281);
    assert(_tolower_l('A', japanese) == 'a');
    assert(_isdigit_l('7', japanese) && !_isdigit_l('x', japanese));
    _free_locale(japanese);
}

static void TestBufferedFile() {
    char path[MAX_PATH];
    assert(GetTempFileNameA(".", "io", 0, path));
    FILE* file;
    assert(fopen_s(&file, path, "w+b") == 0);
    assert(fprintf(file, "row %02d", 7) == 6);
    assert(fflush(file) == 0);
    rewind(file);
    char buffer[16];
    assert(fgets(buffer, sizeof(buffer), file) && !strcmp(buffer, "row 07"));
    rewind(file);
    assert(fread_s(buffer, sizeof(buffer), 2, 2, file) == 2);
    assert(!memcmp(buffer, "row ", 4));
    assert(fread(buffer, 1, 4, file) == 2 && feof(file));
    assert(!memcmp(buffer, "07", 2));
    assert(fclose(file) == 0);
    assert(DeleteFileA(path));
    assert(fopen_s(&file, path, "rb") == ENOENT && !file);
    unsigned long system_error;
    assert(_get_doserrno(&system_error) == 0 && system_error == ERROR_FILE_NOT_FOUND);
}

static void TestBinaryDescriptor() {
    char path[MAX_PATH];
    assert(GetTempFileNameA(".", "fd", 0, path));
    int fd;
    assert(_sopen_s(&fd, path, _O_RDWR | _O_BINARY, _SH_DENYRW, 0) == 0);
    assert(!_isatty(fd));
    HANDLE handle = reinterpret_cast<HANDLE>(_get_osfhandle(fd));
    assert(handle != INVALID_HANDLE_VALUE && GetFileType(handle) == FILE_TYPE_DISK);
    const unsigned char data[] = { 'A', '\n', '\r', 0x1a, 0, 0xff };
    assert(_write(fd, data, sizeof(data)) == sizeof(data));
    assert(_commit(fd) == 0);
    assert(_lseeki64(fd, -3, SEEK_END) == 3);
    unsigned char buffer[8];
    assert(_read(fd, buffer, sizeof(buffer)) == 3);
    assert(!memcmp(buffer, data + 3, 3));
    assert(_read(fd, buffer, 1) == 0);
    assert(_lseeki64(fd, 0, SEEK_SET) == 0);
    assert(_read(fd, buffer, sizeof(buffer)) == sizeof(data));
    assert(!memcmp(buffer, data, sizeof(data)));
    assert(_close(fd) == 0);
    // The exclusive descriptor must have released its underlying file handle.
    assert(_sopen_s(&fd, path, _O_RDONLY | _O_BINARY, _SH_DENYRW, 0) == 0);
    assert(_read(fd, buffer, sizeof(buffer)) == sizeof(data));
    assert(!memcmp(buffer, data, sizeof(data)));
    assert(_close(fd) == 0);
    assert(DeleteFileA(path));
}

static void TestBinaryWideOutput() {
    char path[MAX_PATH];
    assert(GetTempFileNameA(".", "wc", 0, path));
    FILE* file;
    assert(fopen_s(&file, path, "w+b") == 0);
    assert(fputwc(0x3042, file) == 0x3042);
    assert(fputwc(L'\n', file) == L'\n');
    assert(fflush(file) == 0);
    rewind(file);
    unsigned char buffer[4];
    assert(fread(buffer, 1, sizeof(buffer), file) == 4);
    assert(!memcmp(buffer, "\x42\x30\x0a\x00", 4));
    assert(fclose(file) == 0);
    assert(DeleteFileA(path));
}

static int exits;
static void FinalCleanup() { assert(exits == 1); }
static void FirstCleanup() { assert(exits++ == 0); }

int main() {
    TestArchiveRegistration();
    TestFile();
    TestText();
    TestPathBuffers();
    TestMultibytePath();
    TestCharacterConversions();
    TestBufferedFile();
    TestBinaryDescriptor();
    TestBinaryWideOutput();
    assert(atexit(FinalCleanup) == 0);
    assert(atexit(FirstCleanup) == 0);
    return 0;
}
