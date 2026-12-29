#pragma once

#include "input/ime_messages.h"
#include "io/system.h"

static const char* ime_result;
static const char* ime_composition;
static unsigned ime_queries;

// Return byte counts as the Japanese ANSI API does. The caller must append the NUL.
extern "C" LONG WINAPI ImmGetCompositionStringA(HIMC context, DWORD index, LPVOID buffer,
                                               DWORD capacity) {
    assert(context == g_Ime.context);
    ++ime_queries;
    if (index == GCS_RESULTREADSTR || index == GCS_CURSORPOS) {
        assert(!buffer && !capacity);
        return index == GCS_RESULTREADSTR && ime_result ? 1 : 0;
    }
    assert(capacity == ImeState::kCompositionCapacity - 1);
    if (index == GCS_COMPATTR) {
        assert(buffer == g_Ime.attributes);
        size_t count = strlen(ime_composition);
        memset(buffer, ATTR_TARGET_CONVERTED, count);
        return count;
    }
    assert(buffer == g_Ime.composition);
    assert(index == GCS_COMPSTR || index == GCS_RESULTSTR);
    const char* text = index == GCS_COMPSTR ? ime_composition : ime_result;
    size_t count = strlen(text);
    assert(count <= capacity);
    memcpy(buffer, text, count);
    return count;
}

static void TestImeEditing() {
    // The framework startup test obtains a real candidate area. The fixture
    // here supplies the ANSI composition stream without a window.
    g_Ime.context = reinterpret_cast<HIMC>(&g_Ime);
    g_Ime.SetActive(true);
    g_Ime.limit = 6;
    g_Ime.SetText("ab");
    g_Ime.caret = 1;
    ime_composition = "xy";
    UpdateImeComposition();
    assert(ime_queries == 4 && g_Ime.attributes[1] == ATTR_TARGET_CONVERTED);
    InsertImeByte('X');
    assert(!g_Ime.text_changed && g_Ime.caret == 1 && !strcmp(g_Ime.ReadText(), "ab"));
    assert(!strcmp(g_Ime.ReadComposition(), "xy"));

    // Insert a complete double-byte character at the caret while another is pending.
    ime_result = "\x82\xa0";
    ime_composition = "z";
    UpdateImeComposition();
    assert(ime_queries == 9 && g_Ime.text_changed && g_Ime.composition_changed);
    assert(!strcmp(g_Ime.ReadText(), "a\x82\xa0" "b") && g_Ime.caret == 3);
    assert(!strcmp(g_Ime.ReadComposition(), "z"));
    ime_composition = "";
    ime_result = NULL;
    UpdateImeComposition();
    assert(!*g_Ime.ReadComposition());

    g_Ime.caret = 1;
    DeleteImeCharacter();
    assert(g_Ime.text_changed && !strcmp(g_Ime.ReadText(), "ab"));
    InsertImeByte('X');
    assert(g_Ime.caret == 2 && !strcmp(g_Ime.ReadText(), "aXb"));
    DeleteImeCharacter();
    assert(!strcmp(g_Ime.ReadText(), "aX"));
    DeleteImeCharacter();
    assert(!g_Ime.text_changed && g_Ime.caret == 2);

    // Byte limits clip the suffix and back up the caret on overflow.
    g_Ime.limit = 2;
    InsertImeByte('Z');
    assert(g_Ime.text_changed && !strcmp(g_Ime.ReadText(), "aX") && g_Ime.caret == 2);
    ime_result = "\x82\xa0";
    g_Ime.caret = 1;
    CommitImeComposition();
    assert(!*g_Ime.composition && !strcmp(g_Ime.ReadText(), "a") && g_Ime.caret == 1);

    // The last retained byte alone decides whether the limit splits a character.
    const unsigned char values[] = { 0x80, 0x81, 0x9f, 0xa0, 0xdf, 0xe0, 0xfe, 0xff };
    const bool truncated[] = { false, true, true, false, false, true, true, false };
    for (int i = 0; i < 8; ++i) {
        char result[] = { 'a', static_cast<char>(values[i]), 'b', 0 };
        g_Ime.SetText("");
        ime_result = result;
        CommitImeComposition();
        assert(g_Ime.text_changed && !*g_Ime.composition && g_Ime.caret == 0);
        const char* text = g_Ime.ReadText();
        assert(text[0] == 'a' && !text[2]);
        assert(text[1] == (truncated[i] ? 0 : result[1]));
    }
    ime_result = NULL;
    g_Ime.SetActive(false);
}

static void TestImeMessages() {
    assert(!HandleImeMessage(NULL, WM_CHAR, 'X', 0));
    g_Ime.SetActive(true);
    g_Ime.limit = 24;
    g_Ime.SetText("a\x82\xa0" "b");
    assert(HandleImeMessage(NULL, WM_KEYDOWN, VK_LEFT, 0) && !g_Ime.caret);
    assert(HandleImeMessage(NULL, WM_KEYDOWN, VK_RIGHT, 0) && g_Ime.caret == 1);
    assert(HandleImeMessage(NULL, WM_KEYDOWN, VK_RIGHT, 0) && g_Ime.caret == 3);
    assert(HandleImeMessage(NULL, WM_KEYDOWN, VK_LEFT, 0) && g_Ime.caret == 1);
    assert(HandleImeMessage(NULL, WM_KEYDOWN, VK_DELETE, 0));
    assert(g_Ime.text_changed && !strcmp(g_Ime.ReadText(), "ab"));

    // WM_CHAR falls through for printable bytes. Backspace acts only on keydown.
    assert(!HandleImeMessage(NULL, WM_CHAR, 'X', 0));
    assert(g_Ime.caret == 2 && !strcmp(g_Ime.ReadText(), "aXb"));
    assert(HandleImeMessage(NULL, WM_KEYDOWN, VK_BACK, 0));
    assert(HandleImeMessage(NULL, WM_CHAR, VK_BACK, 0));
    assert(HandleImeMessage(NULL, WM_CHAR, VK_TAB, 0));
    assert(HandleImeMessage(NULL, WM_KEYDOWN, VK_RETURN, 0));
    assert(!g_Ime.TakeEnter() && g_Ime.text_changed && g_Ime.caret == 1);
    assert(!strcmp(g_Ime.ReadText(), "ab"));
    assert(!HandleImeMessage(NULL, WM_CHAR, VK_RETURN, 0));
    assert(g_Ime.TakeEnter() && !g_Ime.TakeEnter());

    assert(!HandleImeMessage(NULL, WM_IME_NOTIFY, 0, 0));
    for (int id = IMN_CLOSESTATUSWINDOW; id <= IMN_OPENCANDIDATE; ++id) {
        assert(HandleImeMessage(NULL, WM_IME_NOTIFY, id, 0));
    }
    assert(!HandleImeMessage(NULL, WM_IME_NOTIFY, IMN_SETCONVERSIONMODE, 0));
    unsigned before = ime_queries;
    ime_result = NULL;
    ime_composition = "xy";
    assert(HandleImeMessage(NULL, WM_IME_STARTCOMPOSITION, 0, 0));
    assert(HandleImeMessage(NULL, WM_IME_COMPOSITION, 0, GCS_CURSORPOS));
    assert(ime_queries == before);
    assert(HandleImeMessage(NULL, WM_IME_COMPOSITION, 0, GCS_COMPSTR));
    assert(ime_queries == before + 4 && !strcmp(g_Ime.ReadComposition(), "xy"));
    ime_result = "q";
    assert(HandleImeMessage(NULL, WM_IME_ENDCOMPOSITION, 0, 0));
    assert(!*g_Ime.composition && !strcmp(g_Ime.ReadText(), "aqb") && g_Ime.caret == 2);
    assert(HandleImeMessage(NULL, WM_CHAR, VK_ESCAPE, 0) && !g_Ime.active);
    ime_result = NULL;
}

static void TestTextField() {
    assert(!g_Ime.active && !g_Ime.caret && g_Ime.limit == ImeState::kCapacity - 1);
    TextField field;
    field.Bind(&g_DialogFont, 1200);
    assert(field.limit == 1200 && g_Ime.limit == ImeState::kCapacity - 1);
    const FontStyle& style = field.font->style;
    assert(field.height == style.height && field.margin_x == style.margin_x + style.outline);
    assert(field.margin_y == style.margin_y + style.outline);
    assert(field.Update() == TextField::kInactive);

    g_Ime.SetActive(true);
    g_Ime.SetText("abc");
    g_Ime.caret = 1;
    g_Ime.SetActive(true);
    assert(g_Ime.caret == 1 && !strcmp(g_Ime.text, "abc"));

    // Enter must wait until pending edits have reached the two textures.
    g_Ime.text_changed = true;
    AcceptImeInput();
    assert(!g_Ime.TakeEnter());
    assert(field.Update() == TextField::kEditing && field.frames == 1);
    assert(!g_Ime.text_changed && !field.composition_texture);
    unsigned first = field.text_texture;
    assert(first && textures[first].live);
    assert(field.text.width == style.height / 2 && field.text.height == style.height);
    strcpy_s(g_Ime.composition, sizeof(g_Ime.composition), "X");
    g_Ime.attributes[0] = ATTR_INPUT_ERROR;
    g_Ime.composition_changed = true;
    AcceptImeInput();
    assert(!g_Ime.TakeEnter());
    assert(field.Update() == TextField::kEditing && field.frames == 2);
    assert(!textures[first].live && !g_Ime.ReadComposition());
    unsigned composition = field.composition_texture;
    assert(composition && textures[composition].live);
    assert(field.Update() == TextField::kEditing && field.composition_texture == composition);

    // The unmarked composition overlays one byte at the caret, leaving columns 0 and 2.
    field.frames = 30;
    drawing_field = &field;
    field.Draw(10.0f, 20.0f);
    assert(field_draws == 3);
    drawing_field = NULL;

    std::string value;
    field.Read(value);
    assert(value == "abc");
    unsigned last = field.text_texture;
    AcceptImeInput();
    assert(!*g_Ime.composition && field.Update() == TextField::kAccepted);
    assert(!g_Ime.active && !g_Ime.entered && !field.frames);
    assert(!field.text_texture && !field.composition_texture);
    assert(!textures[last].live && !textures[composition].live);
    field.Release();
    g_Ime.SetActive(true);
    assert(!g_Ime.caret && !*g_Ime.text);
    g_Ime.SetActive(false);
}
