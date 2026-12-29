#pragma once

#include "../battle/test_support.h"

#include "battle/player_info.h"
#include "core/character_id.h"
#include "core/random.h"
#include "fighters/object_manager.h"
#include "fighters/object_trail.h"
#include "../support/direct_input_stub.h"

#include <cmath>

#pragma comment(lib, "d3dx9.lib")

void AttackObject::DrawCollision() { assert(false); }
void CRenderer::Draw(TextureHandle, D3DPRIMITIVETYPE, unsigned int, const void*,
                     unsigned int, DWORD) {
    assert(false);
}

namespace {

// Every action uses a chain long enough for its highest sequence. The real pool
// resolves the frame, copies the parameters and creates any children.
template <int Count>
class ObjectPatterns {
public:
    explicit ObjectPatterns(int loop = -1) {
        for (int i = 0; i < Count; ++i) {
            CharacterPatternData& sequence = sequences[i];
            sequence.frames.resize(1);
            sequence.frames[0].duration = static_cast<short>(1 + i);
            sequence.frames[0].width = 145;
            sequence.frames[0].height = 20;
            sequence.loop = i == loop;
            sequence.previous = i ? &sequences[i - 1] : 0;
            sequence.next = &sequences[(i + 1) % Count];
        }
        for (int id = 800; id <= 1010; ++id) {
            g_CommonCharacterPatterns[id] = sequences;
        }
        g_CommonCharacterTextures.push_back(g_CardBannerTexture);
    }

    ~ObjectPatterns() {
        g_CommonCharacterPatterns.clear();
        g_CommonCharacterTextures.clear();
    }

private:
    CharacterPatternData sequences[Count];
};

void SetupPlayer(PlayerInfo& player, CharacterId character) {
    player.character = character;
    player.palette = 0;
    player.player_index = 0;
    player.control_mode = 0;
    player.deck_slot = 0;
    player.controller = 0;
}

} // namespace
