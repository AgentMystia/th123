#pragma once

#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "graphics/design_elements.h"
#include <deque>

class CNetworkBase;
struct GameConfig;

// The title scene creates this menu and transfers ownership to the menu stack.
class CMenuConnect : public Menu {
public:
    enum State { kCommands, kHost, kAddress, kFavorites, kHistory, kClipboard, kProfiles };
    enum Command {
        kOpenHost, kEnterAddress, kFromFavorites, kFromHistory, kFromClipboard,
        kChooseProfile, kBack, kCommandCount
    };
    enum HostStep { kEnterPort, kAllowSpectators, kWaitingForPlayer };
    enum ClientStep {
        kChooseEndpoint, kAskToPlay, kChooseMode, kWaitingToPlay,
        kOfferWatch = 5, kWaitingToWatch, kError = 10
    };
    enum { kGuideCount = 8, kLeaving = -1 };

    CMenuConnect();
    virtual ~CMenuConnect();
    virtual void OnResume();
    virtual bool Update();
    virtual void Draw();

    CNetworkBase* network;
    signed char state;
    signed char step;
    CDesignBase design;
    CDesignSprite* commands[kCommandCount];
    unsigned char unknown_5c[4];
    TextureHandle digits_texture;
    CTile digits;
    CNumber number;
    CSprite marker;
    CSprite separators;
    TextureHandle list_texture;
    CTile list;
    std::deque<std::string> entries;
    bool playing;
    bool allow_spectators;
    MenuCursor command_cursor;
    unsigned char unknown_3d0[0x14];
    MenuCursor list_cursor;
    MenuGrid editor;
    unsigned short address[4];
    unsigned port;
    std::string endpoint;
    wchar_t address_text[1024];
    GameConfig* config;
    MenuGuide guides[kGuideCount];

    void BeginPort();
    void BeginAddress();
    DialogResult EditPort();
    DialogResult EditAddress();
    bool BeginFavorites();
    bool BeginHistory();
    DialogResult SelectEntry();
    void ReadEndpoint(const std::string& entry);

private:
    void StartHost();
    void StartClient();
    void RememberAddress();
    static int FormatAddress(wchar_t* address, size_t size, const wchar_t* format, ...);
    void UpdateAddress();
    void UpdateList();
    void UpdateClipboard();
    bool UpdateCommands();
    bool UpdateHost();
    bool UpdateClient();
    bool UpdateProfiles();
};

TH123_SIZE(CMenuConnect, 0x118c);
TH123_OFFSET(CMenuConnect, state, 0x08);
TH123_OFFSET(CMenuConnect, design, 0x0c);
TH123_OFFSET(CMenuConnect, commands, 0x40);
TH123_OFFSET(CMenuConnect, digits_texture, 0x60);
TH123_OFFSET(CMenuConnect, digits, 0x64);
TH123_OFFSET(CMenuConnect, number, 0x108);
TH123_OFFSET(CMenuConnect, marker, 0x1d4);
TH123_OFFSET(CMenuConnect, separators, 0x268);
TH123_OFFSET(CMenuConnect, list, 0x300);
TH123_OFFSET(CMenuConnect, entries, 0x3a4);
TH123_OFFSET(CMenuConnect, command_cursor, 0x3bc);
TH123_OFFSET(CMenuConnect, list_cursor, 0x3e4);
TH123_OFFSET(CMenuConnect, editor, 0x3f8);
TH123_OFFSET(CMenuConnect, address, 0x420);
TH123_OFFSET(CMenuConnect, port, 0x428);
TH123_OFFSET(CMenuConnect, endpoint, 0x42c);
TH123_OFFSET(CMenuConnect, config, 0xc48);
TH123_OFFSET(CMenuConnect, guides, 0xc4c);
