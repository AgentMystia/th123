#include "input/file_list.h"
#include "input/direct_input.h"
#include "input/font.h"
#include "io/game_config.h"
#include "io/profiles.h"
#include "replay/replay.h"
#include <assert.h>
#include <string.h>
#include <windows.h>

CTextureManager g_TextureManager;
DirectInput g_DirectInput;
static unsigned released;
static unsigned default_calls;
static unsigned created;
static unsigned draws;
static unsigned last_draw;
static unsigned last_width;
static std::string labels;
static std::string replay_path;
static bool standalone;

static void Touch(const char* path) {
    HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    assert(file != INVALID_HANDLE_VALUE);
    assert(CloseHandle(file));
}

// The test runner gives this executable an empty temporary directory.
void EnsureDefaultProfiles() {
    ++default_calls;
    Touch("profile/default.pf");
}

Replay* CurrentReplay() {
    return &g_Replay;
}

unsigned Replay::ReadVersion(const char* path) const {
    replay_path = path;
    return 0x12345678;
}

bool IsStandalone() {
    return standalone;
}

unsigned GameVersion() {
    return 0x5678;
}

TextureHandle CTextureManager::CreateText(const char* text, CFont* font, unsigned width,
                                          unsigned height, int* text_width, int* text_height) {
    assert(font->style.height == 14 && font->style.line_spacing == 2);
    assert(font->style.outline && height == 256 && !text_width && !text_height);
    labels = text;
    last_width = width;
    return ++created;
}

bool CTextureManager::Release(TextureHandle texture) {
    assert(texture == ++released);
    return true;
}

// The profile controls fixture exercises the GPU-facing tile setup. Here the texture
// handle doubles as a sequence number for verifying page selection and lifetimes.
void CTile::SetTexture(TextureHandle id, int x, int y, int w, int h) {
    assert(id == created && x == 0 && y == 0);
    assert(w == static_cast<int>(last_width) && h == 16);
    texture = id;
    width = static_cast<float>(w);
    height = static_cast<float>(h);
    transform.origin.x = transform.origin.y = transform.rotation = 0;
    transform.scale.x = transform.scale.y = 1;
    uv_origin.x = uv_origin.y = 0;
    uv_step.x = 1;
    uv_step.y = 1.0f / 16.0f;
}

void CTile::Draw(float x, float y, int column, int row) {
    assert(x == 20 && y == 40 && !column);
    assert(texture > released && texture <= created);
    last_draw = (texture - released - 1) * 16 + row;
    ++draws;
}

void CSpriteBase::SetColors(const unsigned long*) {
    assert(false);
}

void CSpriteBase::MultiplyColor(unsigned long) {
    assert(false);
}

static void TestProfiles() {
    assert(CreateDirectoryA("profile", NULL));
    CProfileList profiles;
    assert(profiles.pattern == "profile/*.pf" && profiles.max_bytes == 24);
    assert(profiles.suffix_bytes == 3 && !profiles.include_directories);

    Touch("profile/ignored.txt");
    assert(CreateDirectoryA("profile/ignored.pf", NULL));
    profiles.Refresh();
    assert(default_calls == 1 && profiles.names.size() == 1);
    assert(*profiles.Name(0) == "default.pf" && !profiles.Name(1));
    assert(!profiles.IsDirectory(0) && labels == "default<br>");
    Touch("profile/second.pf");
    profiles.Refresh();
    assert(default_calls == 1 && profiles.names.size() == 2);
    assert(labels.find("second<br>") != std::string::npos);

    std::string name = std::string(23, 'x') + "\x82\xa0z.pf";
    profiles.TrimName(name);
    assert(name == std::string(23, 'x') + "\x82\xa0");
    assert(created == 2 && released == 1 && profiles.pages.size() == 1);
    assert(profiles.pages.front().width == 7 * 7 + 4);
    profiles.Clear();
    assert(released == 2 && profiles.textures.empty() && profiles.names.empty());
}

static void TestReplays() {
    assert(CreateDirectoryA("replay", NULL));
    assert(CreateDirectoryA("replay/sub", NULL));
    Touch("replay/test.rep");
    Touch("replay/other.txt");
    CReplayList replays;
    assert(replays.root == "replay" && replays.current == replays.root);
    assert(replays.pattern == "*.rep" && replays.include_directories);
    assert(replays.max_bytes == 36 && replays.suffix_bytes == 4);
    replays.Refresh();
    assert(replays.names.size() == 2 && replays.directories.size() == 2);
    assert(replays.IsDirectory(0) && !replays.IsDirectory(1) && !replays.IsDirectory(2));
    assert(*replays.Name(0) == "sub" && *replays.Name(1) == "test.rep");
    assert(labels == "<color 40FF40>sub</color><br>test<br>");
    assert(replay_path == "replay/test.rep");
    assert(last_width == 4 * 7 + 4);  // Neither an extension nor a color tag adds width.

    standalone = true;
    std::string text;
    assert(replays.AppendLabel(text, replays.names.begin()) == 3);
    assert(text == "<color 40FF40>sub</color>");
    text.clear();
    assert(replays.AppendLabel(text, replays.names.begin() + 1) == 4);
    assert(text == "<color 404040>test</color>");

    replays.EnterDirectory(1);
    replays.EnterDirectory(2);
    assert(replays.current == replays.root);
    replays.Clear();
    assert(replays.names.empty() && replays.directories.size() == 2);
    replays.Refresh();
    replays.EnterDirectory(0);
    assert(replays.current == "replay/sub");
    replays.Refresh();
    assert(replays.names.empty() && replays.directories.empty());
    assert(replays.pages.empty() && replays.textures.empty() && released == created);
}

static void TestLabelPages() {
    CProfileList profiles;
    for (int i = 0; i < 16; ++i) {
        profiles.names.push_back("long name.pf");
    }
    profiles.BuildLabels();
    assert(profiles.pages.size() == 1 && profiles.textures.size() == 1);
    assert(last_width == 9 * 7 + 4);
    unsigned old_texture = profiles.textures.front();
    profiles.names.push_back("x.pf");
    profiles.BuildLabels();
    assert(released == old_texture);
    assert(profiles.pages.size() == 2 && profiles.textures.size() == 2);
    assert(profiles.pages[0].width == 9 * 7 + 4);
    assert(profiles.pages[1].width == 11 && labels == "x<br>");
    profiles.DrawName(20.0f, 40.0f, 15);
    assert(draws == 1 && last_draw == 15);
    profiles.DrawName(20.0f, 40.0f, 16);
    assert(draws == 2 && last_draw == 16);
    profiles.DrawName(20.0f, 40.0f, 17);
    assert(draws == 2);
    profiles.Clear();
    assert(created == released);
}

int main() {
    CFileList empty;
    empty.pattern = "*.pf";
    empty.Refresh();
    assert(!created && !empty.Name(0));
    TestProfiles();
    TestReplays();
    TestLabelPages();
    return 0;
}
