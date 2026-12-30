// This translation unit belongs exclusively to the development executable.
// None of its functions participate in retail comparison or LINK evidence.
#include "core/math.h"
#include "core/random.h"
#include "io/archive.h"
#include "io/package_file.h"
#include "io/text_resource.h"

#include <cstring>

// Archive and converted-text readers are still missing. Even if a caller
// requests them by mistake, never pass converted bytes to a plain parser.
bool __fastcall RegisterArchive(const char*) {
    return false;
}

HANDLE __stdcall OpenPackageFile(const char*, DWORD* length, DWORD* origin) throw() {
    *length = *origin = 0;
    return 0;
}

bool CPackageFileReader::Read(void*, DWORD) {
    transferred = 0;
    return false;
}

bool TextResource::ReadConverted(const char*) {
    return false;
}

static bool CheckStartup() {
    // Test both static initialization and code from the linked game objects.
    SeedRandom(5489);
    return !g_PackageCount && RandomU32() == 3499211612U && RandomU32() == 581869302U
        && Sin(90) == 1.0f && Cos(180) == -1.0f && Square(-7) == 49;
}

// A negative result lets the original WinMain continue with loose resources.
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
    if (std::strcmp(arguments, "--loose") == 0)
        return -1;
    MessageBoxA(0,
        "TH123 1.10a / x86 development build\n\n"
        "This preview cannot read game archives or converted text.\n"
        "It contains no game data. Keep it separate from your installed copy.\n\n"
        "--self-test   Check startup without game data.\n"
        "--loose        Try the game with a separate directory of plain assets.",
        "TH123 | Development preview", MB_OK | MB_ICONINFORMATION);
    return 0;
}
