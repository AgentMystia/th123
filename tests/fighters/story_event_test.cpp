#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"
#include "../support/hud_design.h"

#include "battle/battle_manager.h"
#include "battle/player_info.h"
#include "core/character_id.h"
#include "fighters/alice.h"
#include "fighters/aya.h"
#include "fighters/komachi.h"
#include "fighters/marisa.h"
#include "fighters/namazu.h"
#include "fighters/object_trail.h"
#include "fighters/patchouli.h"
#include "fighters/reimu.h"
#include "fighters/remilia.h"
#include "fighters/sakuya.h"
#include "fighters/suika.h"
#include "fighters/tenshi.h"
#include "fighters/udonge.h"
#include "fighters/youmu.h"
#include "fighters/yuyuko.h"
#include "input/profile.h"
#include "sound/track.h"

// Real fighter constructors, object pools and story callbacks. A cue that spawns
// an object must also resolve its pattern and initialize the first frame.
#define STORY_FIXTURE(Fighter, Object)                                         \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                    \
    void Fighter::Update() { assert(false); }                                  \
    void Fighter::InitializeAction() { assert(false); }                        \
    void Fighter::HandleInput() { assert(false); }                             \
    void Fighter::CpuInput() { assert(false); }                                \
    void Fighter::NoCardInput() { assert(false); }                             \
    void Object::InitializeAction() { assert(attack_frame == frame_data); }    \
    void Object::Update() { assert(false); }

STORY_FIXTURE(Reimu, ReimuObject)
STORY_FIXTURE(Marisa, MarisaObject)
STORY_FIXTURE(Sakuya, SakuyaObject)
STORY_FIXTURE(Alice, AliceObject)
STORY_FIXTURE(Patchouli, PatchouliObject)
STORY_FIXTURE(Youmu, YoumuObject)
STORY_FIXTURE(Remilia, RemiliaObject)
STORY_FIXTURE(Yuyuko, YuyukoObject)
STORY_FIXTURE(Suika, SuikaObject)
STORY_FIXTURE(Udonge, UdongeObject)
STORY_FIXTURE(Komachi, KomachiObject)
STORY_FIXTURE(Aya, AyaObject)
STORY_FIXTURE(Tenshi, TenshiObject)
STORY_FIXTURE(Namazu, NamazuObject)
#undef STORY_FIXTURE

void AttackObject::DrawCollision() { assert(false); }
ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }

PlayerProfile* Profile(int) { assert(false); return 0; }
CBattleManagerBase* g_BattleManager;
std::map<unsigned int, short> g_TrackLabels;
unsigned int CurrentTrackKey() { assert(false); return 0; }

static unsigned int played_sound;
void SoundManager::Play(ResourceHandle id) { played_sound = id; }
ResourceHandle SoundManager::Load(const char*) { assert(false); return 0; }

namespace {

struct Setup : public PlayerInfo {
    explicit Setup(int id) {
        character = id;
        palette = player_index = 0;
        // Start without a story phase card. The callbacks run independently of the deck.
        control_mode = 0;
        controller = 0;
    }
};

template <class Fighter>
class Performer : public Fighter {
public:
    explicit Performer(Setup* setup) : Fighter(setup) {
        this->position.x = this->position.y = 0;
        this->direction = 1;
        this->opponent = 0;
        this->action = this->sequence = 0;
    }

    // Observe the requested animation without running its unrelated script.
    virtual void SetAction(short action) {
        this->action = action;
        this->sequence = 0;
    }

    virtual void SetAction(short action, short sequence) {
        this->action = action;
        this->sequence = sequence;
    }

    virtual void SetSequence(short sequence) {
        this->sequence = sequence;
    }
};

class Hud : public CInfoManagerBase {
public:
    virtual void Initialize() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Render() { assert(false); }
    virtual void CreateSpiritEffect(int, int, int) { assert(false); }
};

void TestOpening() {
    Setup left(kSakuya), right(kYoumu);
    Performer<Sakuya> actor(&left);
    Performer<Youmu> opponent(&right);
    actor.opponent = &opponent;
    opponent.position.x = 900;
    opponent.direction = -1;
    g_Camera.Initialize(&actor.position.x, &actor.position.y,
                        &opponent.position.x, &opponent.position.y);
    assert(!actor.HandleCustomEvent(1));
    assert(actor.position.x == 100 && actor.action_data[0] == 640 && !actor.action_data[1]);
    assert(g_Camera.lock_x && g_Camera.lock_y && g_Camera.lock_scale);
    assert(g_Camera.position.x == 640 && g_Camera.position.y == 0 && g_Camera.scale == 1);
    assert(!actor.HandleCustomEvent(3));
    assert(!g_Camera.lock_x && !g_Camera.lock_y && !g_Camera.lock_scale);
    assert(!actor.HandleCustomEvent(4) && g_Camera.lock_scale);
    assert(!actor.HandleCustomEvent(6));
    assert(actor.action == 790 && actor.sequence == 2);
    assert(actor.position.x == 480 && actor.position.y == 800 && actor.gravity.y == 0.25f);
    assert(actor.HandleCustomEvent(7) && actor.HandleCustomEvent(51));
    assert(!actor.HandleCustomEvent(5) && !actor.HandleCustomEvent(7));
    assert(!actor.position.x && !actor.position.y && !actor.gravity.y);
    assert(!actor.HandleCustomEvent(9) && actor.action == 795);
    assert(actor.position.x == 70 && actor.position.y == 240 && actor.speed.x == 15);
    assert(!actor.HandleCustomEvent(8) && actor.action == 139);
    assert(actor.objects->Active().size() == 1);
    CharacterObject* cue = actor.objects->Active().front();
    assert(cue->owner == &actor && cue->action == 999 && cue->direction == 1 && cue->layer == 1);
    assert(cue->position.x == 70 && cue->position.y == 240);
    assert(!cue->parameters[0] && !cue->parameters[1] && !cue->parameters[2]);
    assert(!actor.HandleCustomEvent(105));
    assert(actor.position.x == 650 && actor.position.y == 960 && actor.direction == 1);
    assert(actor.HandleCustomEvent(102) && actor.HandleCustomEvent(121));
    actor.action = Character::kStoryIdle;
    assert(!actor.HandleCustomEvent(102) && !actor.HandleCustomEvent(121));
    assert(actor.HandleCustomEvent(104) && actor.HandleCustomEvent(-1));
    g_Camera = Camera();
}

void TestWeather() {
    Setup left(kUdonge), right(kYoumu);
    Performer<Udonge> actor(&left);
    Performer<Youmu> other(&right);
    PatternData effect;
    effect.frames.resize(1);
    Hud hud;
    WeatherManager weather;
    g_InfoManager = &hud;
    g_StageId = 1;
    g_WeatherId = Character::kNoWeather;
    weather.weather = g_WeatherId;
    weather.current_sky = -1;
    weather.skies[g_StageId].resize(Character::kNoWeather + 1, -1);
    g_WeatherEffects[Character::kEndOnCardUse] = 123;
    g_WeatherEffects[Character::kFreeGuardEscape] = 123;
    hud.effects.patterns[123] = &effect;
    hud.effects.textures.push_back(222);

    actor.spawn_effect = false;
    actor.effect_delay = actor.effect_time = 1;
    assert(!actor.HandleCustomEvent(103));
    assert(actor.spawn_effect && actor.effect_delay == 0 && actor.effect_time == 180);
    assert(weather.weather == Character::kEndOnCardUse && hud.effects.active.size() == 1);
    assert(!actor.HandleCustomEvent(104));
    assert(g_VisibleWeather == Character::kFreeGuardEscape && g_WeatherId == Character::kNoWeather);
    assert(hud.effects.active.size() == 2);
    actor.effect_time = 45;
    assert(!actor.HandleCustomEvent(113));
    assert(actor.effect_time == 45 && weather.weather == Character::kEndOnCardUse);
    assert(!actor.HandleCustomEvent(120) && actor.action == 796);
    assert(actor.speed.x == 13 && actor.speed.y == 15 && actor.gravity.y == 0.5f);
    assert(!other.HandleCustomEvent(50) && other.action == 797);
    assert(other.position.x == 1218 && other.position.y == 160);
    assert(!other.HandleCustomEvent(104) && other.action == 796);
    assert(other.speed.x == actor.speed.x && other.speed.y == actor.speed.y);
    g_WeatherEffects.clear();
    g_InfoManager = 0;
    g_WeatherManager = 0;
}

template <class Fighter>
void TestPan(int id, bool moves_to_start) {
    Setup setup(id);
    Performer<Fighter> actor(&setup);
    actor.position.x = 350;
    float right_x = 960, right_y = 0;
    g_Camera.Initialize(&actor.position.x, &actor.position.y, &right_x, &right_y);
    assert(!actor.HandleCustomEvent(1));
    assert(actor.position.x == (moves_to_start ? 100 : 350));
    assert(actor.action_data[0] == 640 && actor.action_data[1] == 0);
    assert(g_Camera.lock_y && g_Camera.fixed_position.y == 640);
    for (int i = 0; i < 127; ++i) {
        assert(actor.HandleCustomEvent(2));
        assert(g_Camera.fixed_position.y == 640 - 5 * i);
    }
    assert(actor.action_data[0] == 5 && actor.action_data[1] == 0);
    for (int hold = 1; hold <= 60; ++hold) {
        assert(actor.HandleCustomEvent(2) == (hold != 60));
        assert(actor.action_data[0] == 0 && actor.action_data[1] == hold);
    }
    assert(!actor.HandleCustomEvent(11));
    assert(g_Camera.position.x == 640 && !g_Camera.position.y);
    g_Camera = Camera();
}

void TestSequenceCues() {
    Setup left(kMarisa), right(kPatchouli);
    Performer<Marisa> actor(&left);
    Performer<Patchouli> opponent(&right);
    actor.opponent = &opponent;
    actor.position.x = 800;
    actor.speed.x = 4;
    assert(!actor.HandleCustomEvent(401));
    assert(actor.action == 788 && actor.sequence == 2);
    assert(actor.direction == -1 && actor.speed.x == -4);
    assert(!actor.HandleCustomEvent(404) && actor.action == 199);
    assert(!opponent.HandleCustomEvent(50));
    assert(opponent.position.x == 480 && opponent.position.y == 900);
    assert(!opponent.HandleCustomEvent(401));
    assert(opponent.action == 788 && opponent.sequence == 2);
    assert(opponent.HandleCustomEvent(402));
}

void TestActorWaits() {
    Setup left(kAya), right(kSuika);
    Performer<Aya> actor(&left);
    Performer<Suika> opponent(&right);
    assert(!actor.HandleCustomEvent(52) && actor.action == 791);
    actor.sequence = 1;
    assert(actor.HandleCustomEvent(53));
    actor.sequence = 2;
    assert(!actor.HandleCustomEvent(53));
    actor.sequence = 4;
    assert(!actor.HandleCustomEvent(53));
    assert(!opponent.HandleCustomEvent(50));
    assert(opponent.HandleCustomEvent(51));
    opponent.sequence = 3;
    assert(!opponent.HandleCustomEvent(51));
    opponent.opponent = &actor;
    actor.position.x = 200;
    actor.direction = 1;
    assert(!opponent.HandleCustomEvent(105));
    // Suika records the horizontal destination for the action to approach.
    assert(opponent.position.x == 480 && opponent.action_values[1] == 450);
    assert(opponent.action == 795 && opponent.HandleCustomEvent(106));
    opponent.sequence = 1;
    assert(!opponent.HandleCustomEvent(106));
}

void TestSpecialArrivals() {
    Setup left(kReimu), right(kTenshi);
    Performer<Reimu> actor(&left);
    Performer<Tenshi> opponent(&right);
    actor.entrance_effect_spawned = 1;
    actor.ResetRound();
    assert(!actor.entrance_effect_spawned);
    actor.opponent = &opponent;
    assert(!actor.HandleCustomEvent(400));
    assert(actor.direction == -1 && actor.action == 780);
    assert(actor.speed.y == -15 && g_Camera.shake_amplitude == 10);
    assert(!actor.HandleCustomEvent(400));
    assert(actor.objects->Active().size() == 1);
    assert(actor.objects->Active().front()->action == 951);
    assert(!actor.HandleCustomEvent(402) && actor.sequence == 8);
    assert(actor.HandleCustomEvent(403));
    actor.action = Character::kIdle;
    assert(!actor.HandleCustomEvent(403));

    g_Camera.Initialize(&actor.position.x, &actor.position.y,
                        &opponent.position.x, &opponent.position.y);
    assert(!opponent.HandleCustomEvent(130));
    for (int i = 180; i > 0; --i) {
        assert(opponent.HandleCustomEvent(131) == (i > 1));
        assert(g_Camera.fixed_position.y == i);
    }
    assert(!opponent.HandleCustomEvent(134) && g_Camera.shake_amplitude == 25);
    opponent.ResetRound();
    assert(!opponent.unknown_86c[1]);
    assert(!opponent.HandleCustomEvent(139) && opponent.unknown_86c[1] == 1);
    g_Camera = Camera();
}

void TestBossEntrance() {
    Setup left(kYuyuko), right(kNamazu);
    Performer<Yuyuko> actor(&left);
    Performer<Namazu> boss(&right);
    assert(!actor.HandleCustomEvent(50) && !boss.HandleCustomEvent(50));
    assert(actor.position.x == 480 && boss.position.x == 480);
    assert(actor.position.y == 960 && boss.position.y == 960);
    assert(actor.gravity.y == 0.1f && boss.gravity.y == 0.1f);
    boss.sounds[2] = 47;
    assert(actor.HandleCustomEvent(400) && !played_sound);
    assert(!boss.HandleCustomEvent(400) && played_sound == 47);
    assert(boss.position.x == 800 && boss.position.y == 960);
    assert(boss.action == 780 && boss.speed.y == -15);
    assert(boss.HandleCustomEvent(401));
    boss.action = Character::kStoryIdle;
    assert(!boss.HandleCustomEvent(401));
    assert(boss.HandleCustomEvent(402));
}

} // namespace

int main() {
    CharacterPatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 5;
    pattern.frames[0].width = pattern.frames[0].height = 32;
    pattern.loop = false;
    pattern.previous = pattern.next = 0;
    g_CommonCharacterPatterns[Character::kIdle] = &pattern;
    g_CommonCharacterPatterns[951] = &pattern;
    g_CommonCharacterPatterns[999] = &pattern;
    g_CommonCharacterTextures.push_back(111);
    TestPan<Reimu>(kReimu, false);
    TestPan<Remilia>(kRemilia, false);
    TestPan<Alice>(kAlice, true);
    TestPan<Komachi>(kKomachi, true);
    TestPan<Aya>(kAya, true);
    TestPan<Suika>(kSuika, true);
    TestPan<Tenshi>(kTenshi, true);
    TestOpening();
    TestSequenceCues();
    TestActorWaits();
    TestSpecialArrivals();
    TestWeather();
    TestBossEntrance();
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
