#pragma once

#include "framework/application.h"
#include "graphics/device.h"
#include "input/ime.h"

#include <assert.h>
#include <string.h>

static int mode_switches;

void GraphicsDevice::ToggleFullscreen() {
    g_GraphicsDevice.presentation.Windowed = !g_GraphicsDevice.presentation.Windowed;
    ++mode_switches;
}

extern "C" LONG WINAPI ImmGetCompositionStringA(HIMC context, DWORD index, LPVOID data,
                                               DWORD capacity) {
    assert(context == g_Ime.context);
    if (index == GCS_RESULTREADSTR || index == GCS_CURSORPOS) {
        assert(!data && !capacity);
        return 0;
    }
    assert(capacity >= 1);
    if (index == GCS_COMPATTR) {
        *static_cast<unsigned char*>(data) = ATTR_CONVERTED;
    } else {
        assert(index == GCS_COMPSTR || index == GCS_RESULTSTR);
        *static_cast<char*>(data) = index == GCS_COMPSTR ? 'x' : 'y';
    }
    return 1;
}

static void CheckWindowMessages() {
    Application& app = g_Application;
    app.settings.show_cursor = false;
    g_GraphicsDevice.presentation.Windowed = TRUE;
    assert(app.HandleMessage(0, WM_SYSCOMMAND, SC_SCREENSAVE, 0) == 1);
    assert(app.HandleMessage(0, WM_SYSCOMMAND, SC_MONITORPOWER, 0) == 1);
    assert(!app.HandleMessage(0, WM_SYSKEYUP, VK_RETURN, 0) && !mode_switches);
    assert(!app.HandleMessage(0, WM_SYSKEYDOWN, VK_RETURN, 0));
    assert(!g_GraphicsDevice.presentation.Windowed && mode_switches == 1);
    assert(!app.HandleMessage(0, WM_SYSKEYDOWN, VK_RETURN, 0));
    assert(g_GraphicsDevice.presentation.Windowed && mode_switches == 2);

    app.settings.ime = true;
    g_Ime.SetActive(true);
    g_Ime.SetText("A\x82\xa0" "B");
    g_Ime.caret = 3;
    app.HandleMessage(0, WM_KEYDOWN, VK_LEFT, 0);
    assert(g_Ime.caret == 1);
    app.HandleMessage(0, WM_KEYDOWN, VK_RIGHT, 0);
    assert(g_Ime.caret == 3);
    app.HandleMessage(0, WM_KEYDOWN, VK_BACK, 0);
    assert(g_Ime.caret == 1 && !strcmp(g_Ime.ReadText(), "AB"));

    app.HandleMessage(0, WM_IME_COMPOSITION, 0, GCS_COMPSTR);
    assert(!strcmp(g_Ime.ReadComposition(), "x"));
    app.HandleMessage(0, WM_IME_ENDCOMPOSITION, 0, 0);
    assert(!strcmp(g_Ime.ReadText(), "AyB"));
    app.HandleMessage(0, WM_KEYDOWN, VK_RETURN, 0);
    assert(g_Ime.TakeEnter());
    app.HandleMessage(0, WM_CHAR, VK_ESCAPE, 0);
    assert(!g_Ime.active);

    app.running = true;
    app.HandleMessage(0, WM_DESTROY, 0, 0);
    MSG message;
    assert(!app.running && PeekMessageA(&message, 0, WM_QUIT, WM_QUIT, PM_REMOVE));
    assert(message.message == WM_QUIT);
}
