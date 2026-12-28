#pragma once

#include "input/ime.h"
#include "io/text.h"

static void MoveImeCaret(int direction) {
    if (direction < 0) {
        if (g_Ime.caret < 2) {
            g_Ime.caret = 0;
        } else if (IsSjisLeadByte(g_Ime.text[g_Ime.caret - 2])) {
            g_Ime.caret -= 2;
        } else {
            --g_Ime.caret;
        }
    } else if (direction > 0 && g_Ime.text[g_Ime.caret]) {
        if (g_Ime.caret >= ImeState::kCapacity - 2) {
            g_Ime.caret = ImeState::kCapacity - 1;
        }
        if (IsSjisLeadByte(g_Ime.text[g_Ime.caret])) {
            g_Ime.caret += 2;
        } else {
            ++g_Ime.caret;
        }
        if (g_Ime.caret > g_Ime.limit) {
            g_Ime.caret = g_Ime.limit;
        }
    }
}

// Return true when the window procedure should stop processing the message.
static bool __stdcall HandleImeMessage(HWND window, UINT message, WPARAM key, LPARAM flags) {
    if (!g_Ime.active) {
        return false;
    }
    switch (message) {
    case WM_IME_STARTCOMPOSITION:
    case WM_IME_COMPOSITION:
        if (flags & GCS_COMPSTR) {
            UpdateImeComposition();
        }
        return true;
    case WM_CHAR:
        // Printable bytes update the field and continue to normal window processing.
        switch (key) {
        case VK_ESCAPE:
            g_Ime.active = false;
            return true;
        case VK_RETURN:
            AcceptImeInput();
            break;
        case VK_BACK:
        case VK_TAB:
            return true;
        default:
            InsertImeByte(static_cast<char>(key));
            break;
        }
        break;
    case WM_KEYDOWN:
        switch (key) {
        case VK_RETURN:
            AcceptImeInput();
            return true;
        case VK_LEFT:
            MoveImeCaret(-1);
            return true;
        case VK_RIGHT:
            MoveImeCaret(1);
            return true;
        case VK_BACK:
            if (g_Ime.caret > 0) {
                MoveImeCaret(-1);
                DeleteImeCharacter();
            }
            return true;
        case VK_DELETE:
            DeleteImeCharacter();
            return true;
        default:
            WORD text[10] = {};
            if (ToAscii(key, flags >> 16, NULL, text, 1) > 0) {
                return false;
            }
            return true;
        }
    case WM_IME_ENDCOMPOSITION:
        CommitImeComposition();
        return true;
    case WM_IME_NOTIFY:
        switch (key) {
        case IMN_CLOSESTATUSWINDOW:
        case IMN_OPENSTATUSWINDOW:
        case IMN_CHANGECANDIDATE:
        case IMN_CLOSECANDIDATE:
        case IMN_OPENCANDIDATE:
            return true;
        }
        break;
    case WM_IME_SETCONTEXT:
        // The game draws composition and attributes itself.
        DefWindowProcA(window, WM_IME_SETCONTEXT, key, flags & ~ISC_SHOWUIALL);
        return true;
    }
    return false;
}
