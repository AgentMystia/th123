#include "battle/cards.h"
#include "input/font.h"
#include "io/text_resource.h"

#include <cassert>
#include <cstring>
#include <string>
#include <vector>

CTextureManager g_TextureManager;
CFont g_CardFont;
unsigned int g_CardWidth;
unsigned int g_CardHeight;

CFont::CFont() {}
CFont::~CFont() {}

namespace {

struct Reader : CardReader {
    using CardReader::ReadAll;
    using CardReader::ReadDeck;
};

std::vector<std::string> requested_cards;
std::vector<std::string> requested_pages;

std::string Number(int value) {
    char text[32];
    wsprintfA(text, "%d", value);
    return text;
}

} // namespace

// Supply only the file contents. The CSV parser and both cursors are game code.
bool __fastcall TextResource::Open(const char* path) {
    assert(!strcmp(path, "sample.csv"));
    std::string rows;
    for (int id = 1; id <= 17; ++id) {
        rows += Number(id) + ",Card" + Number(id);
        rows += ",2,5000,First line<br>Second line,360,4,12,3,34,2,-1,1,-1,9\n";
    }
    size = rows.size();
    text = new char[size + 1];
    std::memcpy(text, rows.c_str(), size + 1);
    return true;
}

TextureHandle CTextureManager::Load(const char* path, unsigned int* width, unsigned int* height) {
    assert(width == &g_CardWidth && height == &g_CardHeight);
    *width = 64;
    *height = 96;
    requested_cards.push_back(path);
    return 100 + requested_cards.size();
}

TextureHandle CTextureManager::CreateText(const char* names, CFont* font, unsigned int width,
                                          unsigned int height, int* text_width, int* text_height) {
    assert(font == &g_CardFont && width == 512 && height == 256);
    assert(!text_width && !text_height);
    requested_pages.push_back(names);
    return 200 + requested_pages.size();
}

namespace {

void CheckMetadata(const CardMap& cards) {
    assert(cards.size() == 17);
    const CardDefinition& first = cards.begin()->second;
    assert(first.name == "Card1");
    assert(first.type == CardDefinition::kSpell && first.cost == 5000);
    assert(first.description == "First line<br>Second line");
    assert(first.story_duration == 360 && first.rarity == 4);
    assert(first.rewards[0] == 12 && first.reward_rarity[0] == 3);
    assert(first.rewards[1] == 34 && first.reward_rarity[1] == 2);
    assert(first.rewards[2] == -1 && first.reward_rarity[2] == 1);
    assert(first.reward_character == -1 && first.display_order == 9);
    assert(!first.text && !first.image);
    assert(requested_pages.empty() && requested_cards.empty());
}

void TestMetadata() {
    Reader reader;
    CardMap cards;
    reader.ReadAll("sample", "sample.csv", 0, &cards);
    CheckMetadata(cards);
    cards.clear();
    CardDeck deck;
    deck.push_back(2);
    reader.ReadDeck("sample", "sample.csv", 0, &cards, deck);
    CheckMetadata(cards);
}

void TestPages() {
    Reader reader;
    CardMap cards;
    CardTextures textures;
    reader.ReadAll("sample", "sample.csv", &textures, &cards);
    assert(cards.size() == 17 && textures.size() == 19);
    assert(requested_cards.size() == 17 && requested_pages.size() == 2);
    assert(requested_cards.front() == "data/card/sample/card001.bmp");
    assert(requested_cards.back() == "data/card/sample/card017.bmp");
    assert(textures[15] == 116 && textures[16] == 201);
    assert(textures[17] == 117 && textures[18] == 202);
    std::string names;
    for (int id = 1; id <= 16; ++id) {
        names += "Card" + Number(id) + "<br>";
        assert(cards[id].image == 100 + id && cards[id].text == 201);
        assert(cards[id].text_y == 16 * (id - 1));
    }
    assert(requested_pages[0] == names);
    assert(requested_pages[1] == "Card17<br>");
    assert(cards[17].text == 202 && cards[17].text_y == 0);
}

void TestFilteredDeck() {
    requested_cards.clear();
    requested_pages.clear();
    Reader reader;
    CardMap cards;
    CardTextures textures;
    CardDeck deck;
    deck.push_back(15);
    deck.push_back(4);
    deck.push_back(4);
    reader.ReadDeck("sample", "sample.csv", &textures, &cards, deck);
    assert(cards.size() == 2 && textures.size() == 3);
    assert(requested_cards.size() == 2 && requested_pages.size() == 1);
    assert(requested_cards[0] == "data/card/sample/card004.bmp");
    assert(requested_cards[1] == "data/card/sample/card015.bmp");
    assert(requested_pages[0] == "Card4<br>Card15<br>");
    assert(cards[4].image == 101 && cards[15].image == 102);
    assert(cards[4].text == 201 && cards[15].text == 201);
    assert(cards[4].text_y == 0 && cards[15].text_y == 16);
}

void TestFinalUnselectedRow() {
    requested_cards.clear();
    requested_pages.clear();
    Reader reader;
    CardMap cards;
    CardTextures textures;
    CardDeck deck;
    for (short id = 1; id <= 16; ++id) {
        deck.push_back(id);
    }
    reader.ReadDeck("sample", "sample.csv", &textures, &cards, deck);
    assert(cards.size() == 16 && textures.size() == 18);
    assert(requested_pages.size() == 2 && requested_pages.back().empty());
    assert(cards[16].text == 201 && textures.back() == 202);
}

} // namespace

int main() {
    TestMetadata();
    TestPages();
    TestFilteredDeck();
    TestFinalUnselectedRow();
    return 0;
}
