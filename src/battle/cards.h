#pragma once

#include "core/card_deck.h"
#include "graphics/sprite.h"

#include <deque>
#include <map>
#include <string>

struct CardDefinition {
    enum Type { kSkill = 1, kSpell = 2 };

    std::string name;
    char type;
    // For skill cards this column holds a slot (0 to 31) and the hand cost is one.
    union {
        unsigned short cost;
        unsigned short story_hp;
    };
    std::string description;
    // The sixth column supplies the time limit for story opponents. Its
    // interpretation for other card types is still unknown.
    union {
        short story_duration;
        unsigned short parameter;
    };
    // A deck reward can offer up to three alternatives, each with its own roll.
    char rarity;
    short rewards[3];
    char reward_rarity[3];
    int reward_character;
    short display_order;
    TextureHandle text;
    TextureHandle image;
    // The text row exists only when a texture was requested. Metadata-only
    // records copy this storage without a defined integer value.
    union {
        int text_y;
    };
};

TH123_SIZE(CardDefinition, 0x60);
TH123_OFFSET(CardDefinition, cost, 0x1e);
TH123_OFFSET(CardDefinition, story_hp, 0x1e);
TH123_OFFSET(CardDefinition, description, 0x20);
TH123_OFFSET(CardDefinition, story_duration, 0x3c);
TH123_OFFSET(CardDefinition, rarity, 0x3e);
TH123_OFFSET(CardDefinition, rewards, 0x40);
TH123_OFFSET(CardDefinition, reward_rarity, 0x46);
TH123_OFFSET(CardDefinition, reward_character, 0x4c);
TH123_OFFSET(CardDefinition, display_order, 0x50);
TH123_OFFSET(CardDefinition, image, 0x58);
TH123_OFFSET(CardDefinition, text_y, 0x5c);

typedef std::deque<TextureHandle> CardTextures;
typedef std::map<int, CardDefinition> CardMap;

// The system catalogue and the per-character catalogues use the same reader.
// Loading a system set expects the previous textures to have been released.
class CardReader {
public:
    bool LoadSystemCards(unsigned char red, unsigned char green, unsigned char blue);
    void ReleaseSystemCards();

protected:
    // Textured rows must have distinct IDs in ascending order. Passing a null
    // texture deque reads every definition without loading graphics.
    void ReadDeck(const char* name, const char* path, CardTextures* textures, CardMap* definitions,
                  const CardDeck& deck);
    void ReadAll(const char* name, const char* path, CardTextures* textures, CardMap* definitions);
};

extern CardReader g_CardReader;

class CardCatalog : public CardReader {
public:
    void Clear();
    // Search character definitions first, then the system cards.
    CardDefinition* Find(int id);
    bool LoadDeck(int character, bool story, const CardDeck& deck);
    bool LoadAll(int character, bool story, bool load_textures);

    CardTextures textures;
    CardMap definitions;
};

TH123_SIZE(CardCatalog, 0x20);

class BattleDeck : public CardCatalog {
public:
    enum { kDeckSize = 20, kMaxCopies = 4, kShuffleSteps = 100 };

    ~BattleDeck();
    void ReleaseCards();
    bool Load(int character, bool story, bool all);
    void IndexSkills();
    // Draw the front card, or -1 if the draw pile is empty.
    short Draw();
    void Return(short id);
    void SetDeck(const CardDeck* cards);
    void Shuffle();
    // Refill from the selected deck. In competitive mode validate and shuffle it.
    void Reset(bool competitive);

    CardDeck initial;
    CardDeck pile;
    unsigned char skill_cards[32];
};

TH123_SIZE(BattleDeck, 0x68);
TH123_OFFSET(BattleDeck, pile, 0x34);
TH123_OFFSET(BattleDeck, skill_cards, 0x48);

struct HandCard {
    short id;
    unsigned short cost;
    CSprite sprite;
};

TH123_SIZE(HandCard, 0x98);

extern CardMap g_SystemCards;
extern CardTextures g_SystemCardTextures;
extern CFont g_CardFont;
extern unsigned int g_CardWidth;
extern unsigned int g_CardHeight;
