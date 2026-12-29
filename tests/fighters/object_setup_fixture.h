#pragma once

#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"
#include "battle/player_info.h"
#include "core/character_id.h"
#include "core/random.h"
#include "fighters/object_manager.h"
#include "fighters/object_trail.h"

#include <algorithm>
#include <cmath>

#pragma comment(lib, "d3dx9.lib")

// Use real object creation, animation dispatch, collision links and trail setup.
// Movement tests also advance the pool. Record sounds and reject draw calls.
void AttackObject::DrawCollision() { assert(false); }
void CRenderer::Draw(TextureHandle, D3DPRIMITIVETYPE, unsigned int, const void*,
                     unsigned int, DWORD) {
    assert(false);
}

static ResourceHandle played_sound;
void SoundManager::Play(ResourceHandle id) { played_sound = id; }
ResourceHandle SoundManager::Load(const char*) { assert(false); return 0; }

namespace {

void ResetObjectTestState() {
    assert(g_CommonCharacterPatterns.empty() && g_CommonCharacterTextures.empty());
    std::fill(g_GroundHeight, g_GroundHeight + kStageWidth, 0.0f);
    g_Difficulty = 0;
    g_VisibleWeather = 0;
    played_sound = 0;
    capture = Capture();
    SeedRandom(5489);
}

// The fighter copies pointers to these chains. Keep them alive until after its
// destructor and give each action its own frames, even when the sizes agree.
class ObjectPatterns {
public:
    ObjectPatterns(int count, int loop_action, int loop_sequence)
        : count(count), sequences(new CharacterPatternData[kActions * count]) {
        ResetObjectTestState();
        for (int id = kFirst; id <= kLast; ++id) {
            CharacterPatternData* chain = sequences + (id - kFirst) * count;
            for (int i = 0; i < count; ++i) {
                CharacterPatternData& entry = chain[i];
                entry.frames.resize(1);
                entry.frames[0].duration = static_cast<short>(1 + i);
                entry.frames[0].width = 145;
                entry.frames[0].height = 20;
                entry.loop = id == loop_action && i == loop_sequence;
                entry.previous = i ? &chain[i - 1] : 0;
                entry.next = &chain[(i + 1) % count];
            }
            g_CommonCharacterPatterns[id] = chain;
        }
        g_CommonCharacterTextures.push_back(g_CardBannerTexture);
    }

    ~ObjectPatterns() {
        assert(g_CommonCharacterPatterns.size() == kActions);
        for (int id = kFirst; id <= kLast; ++id) {
            assert(g_CommonCharacterPatterns[id] == sequences + (id - kFirst) * count);
        }
        assert(g_CommonCharacterTextures.size() == 1);
        assert(g_CommonCharacterTextures.front() == g_CardBannerTexture);
        g_CommonCharacterPatterns.clear();
        g_CommonCharacterTextures.clear();
        delete[] sequences;
        ResetObjectTestState();
    }

private:
    ObjectPatterns(const ObjectPatterns&);
    ObjectPatterns& operator=(const ObjectPatterns&);

    enum { kFirst = 800, kLast = 1010, kActions = kLast - kFirst + 1 };
    int count;
    CharacterPatternData* sequences;
};

struct ObjectPlayer : PlayerInfo {
    explicit ObjectPlayer(CharacterId id) {
        character = id;
        palette = 0;
        player_index = 0;
        control_mode = 0;
        deck_slot = 0;
        controller = 0;
    }
};

template <class Fighter, class Object>
struct ObjectFixture {
    ObjectFixture(CharacterId id, int count, int loop_action = -1, int loop_sequence = -1)
        : patterns(count, loop_action, loop_sequence), player(id), actor(&player),
          pool(*static_cast<CharacterObjectManager<Fighter, Object>*>(actor.objects)) {
        actor.opponent = &actor;
    }

    ~ObjectFixture() {
        assert(pool.Active().empty() && pool.pool.free_slots.size() == 256);
    }

    ObjectPatterns patterns;
    ObjectPlayer player;
    Fighter actor;
    CharacterObjectManager<Fighter, Object>& pool;
};

template <class Object, size_t Count>
Object& CreateAtTestPoint(Character& actor, short action, const float (&args)[Count],
                         char direction = -1) {
    CharacterObject* object = actor.objects->Create(0, &actor, action, 100, 60, direction, 1,
                                                   args, static_cast<int>(Count));
    assert(object->action == action && object->owner == &actor);
    return *static_cast<Object*>(object);
}

} // namespace
