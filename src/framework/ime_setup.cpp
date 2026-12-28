#include "input/ime.h"
#include "io/system.h"

void InitializeIme() {
    g_Ime.context = ImmGetContext(g_System.window);
    CANDIDATEFORM form;
    form.dwIndex = 0;
    form.dwStyle = CFS_EXCLUDE;
    RECT window;
    GetWindowRect(g_System.window, &window);
    form.rcArea.left = 0;
    form.rcArea.top = 0;
    form.rcArea.right = window.right - window.left;
    form.rcArea.bottom = window.bottom - window.top;
    ImmSetCandidateWindow(g_Ime.context, &form);
}
