#include "framework/fatal_error.h"
#include <windows.h>

void ReportFatalError(const char* message, const char* caption) {
    MessageBoxA(0, message, caption, MB_OK);
    throw 0;
}
