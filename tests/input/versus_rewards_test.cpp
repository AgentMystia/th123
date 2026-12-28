#include "battle/cards.h"
#include "battle/match_setup.h"
#include "core/character_name.h"
#include "core/random.h"
#include "game/match.h"
#include "game/state.h"
#include "input/controls.h"
#include "input/font.h"
#include "input/profile.h"
#include "input/progress.h"
#include "io/text_resource.h"
#include "../support/profile_graphics.h"

#include <assert.h>
#include <string.h>
#include <set>

CardMap g_SystemCards;
CFont g_CardFont;
unsigned int g_CardWidth;
unsigned int g_CardHeight;

TextureHandle CTextureManager::Load(const char*, unsigned int*, unsigned int*) {
    assert(false);
    return 0;
}

TextureHandle CTextureManager::CreateText(const char*, CFont*, unsigned int, unsigned int, int*, int*) {
    assert(false);
    return 0;
}

// The production destructor shares a translation unit with the full fighter.
BattleDeck::~BattleDeck() {
    ReleaseCards();
}

#include "progress_defaults_checks.h"

// Supply metadata only. The parser, catalog lookup and reward logic are real.
// Low IDs belong to the system table and never trigger character reward rolls.
static unsigned catalogs[2];

static std::string Label(int player, int id) {
    char name[32];
    wsprintfA(name, "%c%d", 'A' + player, id);
    return name;
}

static std::string RewardTable(const char* path) {
    int player = strcmp(path, "data/csv/left/spellcard.csv") == 0 ? 0 : 1;
    if (player)
        assert(!strcmp(path, "data/csv/right/spellcard.csv"));
    ++catalogs[player];
    const CardDeck& deck = g_MatchSetup.players[player].deck;
    std::set<short> ids(deck.begin(), deck.end());
    std::string rows;
    for (std::set<short>::iterator it = ids.begin(); it != ids.end(); ++it) {
        if (*it >= 100) {
            char id[32];
            wsprintfA(id, "%d,", *it);
            rows += id + Label(player, *it) + ",2,1,Card,0,3,-1,0,-1,0,-1,0,-1,0\n";
        }
    }
    return rows;
}

bool __fastcall TextResource::Open(const char* path) {
    std::string rows;
    if (loading_defaults) {
        if (!DefaultTable(path, rows))
            return false;
    } else {
        rows = RewardTable(path);
    }
    size = rows.size();
    text = new char[size + 1];
    memcpy(text, rows.c_str(), size + 1);
    return true;
}

static void LoadProfiles(bool retail) {
    assert(CreateDirectoryA("profile", 0));
    if (retail) {
        assert(MoveFileA("fixture.bin", "profile/duel.pf"));
    } else {
        PlayerProfile profile;
        memset(&profile.keyboard, 0, sizeof(profile.keyboard));
        memset(&profile.gamepad, 0, sizeof(profile.gamepad));
        profile.controller.control_option = 0;
        profile.keyboard.device = profile.selected_device = kKeyboardDevice;
        for (int player = 0; player < 2; ++player) {
            CardDeck& deck = profile.decks[player][player];
            for (int i = 0; i < 18; ++i)
                deck.push_back(static_cast<short>(100 + i / 3));
            deck.push_back(1);
            deck.push_back(1);
        }
        assert(profile.Save("duel.pf"));
    }
    for (int player = 0; player < 2; ++player) {
        assert(g_PlayerProfiles[player].Load("duel.pf"));
        g_MatchSetup.players[player].character = player;
        g_MatchSetup.players[player].deck_slot = static_cast<signed char>(player);
    }
}

static void PlayCards(CardDeck used[2]) {
    g_GameMode = kVersusPlayerMode;
    g_PlayerDevices[0] = kKeyboardDevice;
    g_PlayerDevices[1] = kNoDevice;
    SeedRandom(5489);
    PrepareVersusMatch();
    assert(g_MatchSetup.seed == 3499211612U);
    SeedRandom(g_MatchSetup.seed);

    // Model each fighter spending the first ten cards of a shuffled legal deck.
    for (int player = 0; player < 2; ++player) {
        const PlayerInfo& info = g_MatchSetup.players[player];
        assert(info.controller == &g_PlayerProfiles[player].controller);
        assert(info.deck == g_PlayerProfiles[player].decks[player][player]);
        BattleDeck deck;
        deck.SetDeck(&info.deck);
        deck.Reset(true);
        assert(deck.pile.size() == BattleDeck::kDeckSize);
        for (int i = 0; i < 10; ++i)
            used[player].push_back(deck.Draw());
    }
}

static void CheckText(const std::string& text, int rows, bool first) {
    enum { kSize = 512, kLine = 16 };
    static unsigned pixels[kSize * kSize];
    memset(pixels, 0, sizeof(pixels));

    FontStyle style;
    strcpy_s(style.face, "Arial");
    style.height = kLine;
    style.red_top = style.red_bottom = 255;
    style.green_top = style.green_bottom = 255;
    style.blue_top = style.blue_bottom = 255;
    CFont font;
    font.SetStyle(style);
    font.pixels = font.destination = pixels;
    font.width = font.stride = font.height = kSize;
    font.Draw(text.c_str(), 0, 0);
    assert(font.y == rows * kLine && font.x == 0);
    for (int i = 0; i < rows; ++i) {
        bool name = false, marker = false;
        for (int j = 0; j < kSize * kLine; ++j) {
            unsigned color = pixels[i * kSize * kLine + j];
            if (color >> 24) {
                name |= (color & 0xffffff) == 0xffffff;
                marker |= (color & 0xffffff) == 0xff8080;
            }
        }
        assert(name && marker == first);
    }
}

static void CheckRewards(const CardDeck used[2], bool retail, int copies) {
    GameProgress& progress = *GetGameProgress();
    assert(progress.rewards.empty());
    SeedRandom(5489);
    assert(progress.QueueSystemReward(kReimu));
    assert(progress.QueueDeckRewards(kReimu, used[0]));
    assert(progress.QueueDeckRewards(kMarisa, used[1]));
    // No bonus slots are active. Every eligible draw still advances MT19937
    // four times, including duplicate card IDs that collapse to one reward.
    assert(RandomU32() == (retail ? 2815256116U : 1189375152U));

    static const int sample[2][5] = {{101, 105}, {101, 102, 104, 105}};
    static const int fixture[2][5] = {{102, 201}, {100, 102, 202}};
    const int (*expected)[5] = retail ? fixture : sample;
    const char* suffix = copies == 1 ? "<color FF8080> new</color><br>" : "<br>";
    std::string text;
    int rows = progress.CollectRewards(text);
    assert(progress.rewards.empty());
    std::string labels;
    int count = 0;
    for (int player = 0; player < 2; ++player) {
        assert(catalogs[player] == 2U * copies);
        const GameProgress::CardCounts& cards = progress.character_cards[player];
        unsigned n = 0;
        for (; expected[player][n]; ++n) {
            int id = expected[player][n];
            assert(cards.count(id) && cards.find(id)->second == copies);
            labels += Label(player, id) + suffix;
            ++count;
        }
        assert(cards.size() == n);
    }
    assert(progress.system_cards.size() == 1 && progress.system_cards[1] == copies);
    labels += "System";
    labels += suffix;
    assert(rows == count + 1 && text == labels);
    CheckText(text, rows, copies == 1);
}

static void RunDuel(bool retail) {
    LoadProfiles(retail);
    g_CharacterNames[kReimu] = "left";
    g_CharacterNames[kMarisa] = "right";
    g_SystemCards[1].name = "System";
    g_SystemCards[1].reward_character = kReimu;

    CardDeck used[2];
    PlayCards(used);
    CheckRewards(used, retail, 1);
    CheckRewards(used, retail, 2);

    if (retail) {
        assert(g_PlayerProfiles[0].Save("roundtrip.pf"));
        assert(MoveFileA("profile/roundtrip.pf", "roundtrip.bin"));
    }
    assert(DeleteFileA("profile/duel.pf"));
    assert(RemoveDirectoryA("profile"));

    g_SystemCards.clear();
    g_GameProgress.system_cards.clear();
    for (int player = 0; player < 2; ++player) {
        g_GameProgress.character_cards[player].clear();
        catalogs[player] = 0;
    }
}

int main(int argc, char** argv) {
    CheckProgressDefaults();
    RunDuel(false);
    if (argc == 2 && strcmp(argv[1], "--fixture") == 0)
        RunDuel(true);
    return 0;
}
