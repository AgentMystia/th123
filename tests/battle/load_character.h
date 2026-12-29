#pragma once

#include "battle/pattern.h"

// Pattern parsing has its own test. Check the call boundary here and use a
// single synthetic texture to exercise ownership in the character destructor.
void LoadCharacterPatterns(const char* name, char palette,
                           std::map<int, CharacterPatternData*>* patterns,
                           std::deque<CharacterPatternData>* data,
                           std::vector<TextureHandle>* textures) {
    assert(!strcmp(name, "sample") && palette == 3);
    assert(patterns->empty() && data->empty() && textures->empty());
    textures->push_back(222);
}

namespace {

void CheckCharacterLoad(int player, bool story, int backgrounds) {
    PlayerInfo setup;
    setup.character = 0;
    setup.palette = 3;
    setup.player_index = static_cast<char>(player);
    setup.control_mode = story ? Character::kStoryOpponent : 0;
    setup.controller = 0;
    setup.deck.push_back(123);

    g_CharacterNames[0] = "sample";
    sound_requests = 0;
    capture.spell_backgrounds = backgrounds;
    capture.spell_requests = 0;
    capture.story_deck = !story;
    int textures = capture.releases;
    int sounds = capture.sounds_released;
    {
        Fighter fighter(&setup);
        fighter.LoadResources();
        assert(fighter.textures->size() == 1 && fighter.textures->front() == 222);
        assert(sound_requests == Character::kSoundCount && fighter.sounds[255] == 256);
        assert(capture.story_deck == story);
        assert(fighter.deck.initial == setup.deck && fighter.deck.skill_cards[2] == 123);
        assert(fighter.portrait_texture == 222 && fighter.portrait.texture == 222);
        assert(fighter.portrait.width == 144 && fighter.portrait.height == 192);
        assert(fighter.portrait.transform.scale.x == (player ? -1.0f : 1.0f));
        assert(fighter.portrait.transform.scale.y == 1);
        assert(fighter.auxiliary_textures.size() == backgrounds);
        assert(capture.spell_requests == (backgrounds == 10 ? 10 : backgrounds + 1));
        assert(fighter.cut_in.texture == 222 && fighter.cut_in.player == player);
        assert(fighter.cut_in.sprite.transform.scale.x == fighter.portrait.transform.scale.x);
    }
    // Pattern, card, face and cut-in are released as well as each background.
    assert(capture.releases == textures + 4 + backgrounds);
    assert(capture.sounds_released == sounds + Character::kSoundCount);
}

void TestCharacterLoad() {
    CheckCharacterLoad(0, false, 0);
    CheckCharacterLoad(1, true, 3);
    CheckCharacterLoad(1, false, 10);
}

} // namespace
