#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"
#include "../support/hud_design.h"

#include "battle/battle_manager.h"
#include "battle/player_info.h"
#include "core/character_id.h"
#include "fighters/alice.h"
#include "fighters/aya.h"
#include "fighters/chirno.h"
#include "fighters/iku.h"
#include "fighters/komachi.h"
#include "fighters/marisa.h"
#include "fighters/meirin.h"
#include "fighters/namazu.h"
#include "fighters/object_trail.h"
#include "fighters/patchouli.h"
#include "fighters/reimu.h"
#include "fighters/remilia.h"
#include "fighters/sakuya.h"
#include "fighters/sanae.h"
#include "fighters/suika.h"
#include "fighters/suwako.h"
#include "fighters/tenshi.h"
#include "fighters/udonge.h"
#include "fighters/utsuho.h"
#include "fighters/youmu.h"
#include "fighters/yukari.h"
#include "fighters/yuyuko.h"
#include "input/profile.h"
#include "sound/track.h"

#include <cstring>

// Real fighter constructors, object pools and story callbacks. A cue that spawns
// an object must also resolve its pattern and initialize the first frame.
#define STORY_FIXTURE(Fighter, Object)                                         \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                    \
    void Fighter::Update() { assert(false); }                                  \
    void Fighter::InitializeAction() { assert(false); }                        \
    void Fighter::HandleInput() { assert(false); }                             \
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
STORY_FIXTURE(Chirno, ChirnoObject)
STORY_FIXTURE(Meirin, MeirinObject)
STORY_FIXTURE(Sanae, SanaeObject)
STORY_FIXTURE(Suwako, SuwakoObject)
STORY_FIXTURE(Utsuho, UtsuhoObject)
STORY_FIXTURE(Yukari, YukariObject)
STORY_FIXTURE(Iku, IkuObject)
STORY_FIXTURE(Namazu, NamazuObject)
#undef STORY_FIXTURE

static int cpu_calls;

#define PASSIVE_INPUT(Fighter)                                                 \
    void Fighter::CpuInput() { assert(false); }                                \
    void Fighter::StoryInput() { assert(false); }

PASSIVE_INPUT(Aya)
PASSIVE_INPUT(Chirno)
PASSIVE_INPUT(Yukari)
#undef PASSIVE_INPUT

void Youmu::CpuInput() { ++cpu_calls; }
void Remilia::CpuInput() { ++cpu_calls; }
void Sakuya::CpuInput() { ++cpu_calls; }
void Komachi::CpuInput() { ++cpu_calls; }
void Utsuho::CpuInput() { ++cpu_calls; }
void Sanae::CpuInput() { ++cpu_calls; }
void Marisa::CpuInput() { ++cpu_calls; }
void Yuyuko::CpuInput() { ++cpu_calls; }
void Udonge::CpuInput() { ++cpu_calls; }
void Suwako::CpuInput() { ++cpu_calls; }
void Patchouli::CpuInput() { ++cpu_calls; }
void Alice::CpuInput() { ++cpu_calls; }
void Meirin::CpuInput() { ++cpu_calls; }
void Iku::CpuInput() { ++cpu_calls; }
void Tenshi::CpuInput() { ++cpu_calls; }
void Suika::CpuInput() { ++cpu_calls; }
void Reimu::CpuInput() { ++cpu_calls; }

void Utsuho::Draw() { assert(false); }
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
        this->speed.x = this->speed.y = 0;
        this->gravity.x = this->gravity.y = 0;
        this->direction = 1;
        std::memset(this->counters, 0, sizeof(this->counters));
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

void TestMirroredCues() {
    Setup left(kMeirin), right(kSuwako);
    Performer<Meirin> actor(&left);
    Performer<Suwako> partner(&right);
    assert(!actor.HandleCustomEvent(301) && actor.sequence == 11);
    assert(actor.direction == 1 && actor.action_data[0] == 30);
    assert(actor.HandleCustomEvent(302));
    actor.sequence = 2;
    assert(!actor.HandleCustomEvent(302) && !actor.HandleCustomEvent(304));
    assert(!actor.HandleCustomEvent(409) && !actor.HandleCustomEvent(411));
    assert(!actor.HandleCustomEvent(303) && actor.sequence == 12);
    assert(actor.direction == -1 && actor.action_data[0] == 480);
    assert(actor.HandleCustomEvent(404));
    actor.action = Character::kStoryIdle;
    assert(!actor.HandleCustomEvent(404) && actor.direction == -1);
    partner.clamp_horizontal = false;
    assert(!partner.HandleCustomEvent(3) && partner.clamp_horizontal);
    assert(!partner.HandleCustomEvent(400) && partner.direction == -1);
    assert(partner.position.x == 560 && partner.position.y == 1000);
    assert(partner.action == 780 && partner.sequence == 1);
    assert(!partner.HandleCustomEvent(408) && partner.sequence == 6);
    assert(partner.HandleCustomEvent(409));
    partner.sequence = 7;
    assert(!partner.HandleCustomEvent(409));
    g_Camera = Camera();
}

void TestMovingCamera() {
    Setup left(kChirno), right(kUtsuho);
    Performer<Chirno> actor(&left);
    Performer<Utsuho> partner(&right);
    g_Camera.Initialize(&actor.position.x, &actor.position.y,
                        &partner.position.x, &partner.position.y);
    assert(!actor.HandleCustomEvent(306) && IsFadingOut());
    assert(g_ScreenFade.color == 0xff000000 && g_ScreenFade.speed == 1.0f / 60);
    assert(!actor.HandleCustomEvent(307) && actor.action_values[0] == 4);
    assert(actor.HandleCustomEvent(308) && g_Camera.fixed_position.y == 4);
    actor.action_values[0] = 0.05f;
    assert(!actor.HandleCustomEvent(308) && !actor.action_values[0]);
    assert(!actor.HandleCustomEvent(310) && actor.speed.y == -15);
    assert(actor.position.x == 480 && actor.position.y == 960 && actor.sequence == 15);
    assert(actor.HandleCustomEvent(311));
    actor.sequence = 6;
    assert(!actor.HandleCustomEvent(311));
    assert(!partner.HandleCustomEvent(130) && partner.action_data[0] == 360);
    assert(partner.HandleCustomEvent(131) && g_Camera.fixed_position.y == 360);
    assert(!partner.HandleCustomEvent(408) && partner.speed.y == -6);
    assert(!partner.HandleCustomEvent(409) && g_Camera.fixed_position.y == 560);
    assert(!partner.HandleCustomEvent(312) && !g_Camera.fixed_position.y);
    assert(!partner.HandleCustomEvent(411) && !partner.clamp_horizontal);
    assert(partner.action == 791 && !partner.speed.y);
    g_Camera = Camera();
    g_ScreenFade = ScreenFade();
}

void TestSanaeCues() {
    Setup left(kSanae), right(kMeirin);
    Performer<Sanae> actor(&left);
    Performer<Meirin> opponent(&right);
    actor.opponent = &opponent;
    actor.sounds[201] = 61;
    actor.sounds[202] = 62;
    actor.unknown_86c[0] = actor.unknown_86c[1] = actor.unknown_86c[2] = 0;
    assert(!actor.HandleCustomEvent(315) && actor.unknown_8ae);
    assert(actor.objects->Active().size() == 1);
    CharacterObject* summon = actor.objects->Active().front();
    assert(summon->action == 990 && summon->layer == 2 && summon->parameters[2] == 1);
    assert(!actor.HandleCustomEvent(316) && !actor.unknown_8ae);
    assert(!actor.HandleCustomEvent(319) && actor.position.x == 200);
    actor.position.x = 850;
    assert(actor.HandleCustomEvent(320));
    actor.position.x = 851;
    assert(!actor.HandleCustomEvent(320) && actor.action == Character::kStoryIdle);
    assert(!actor.HandleCustomEvent(328) && actor.action_values[0] == 800);
    assert(actor.HandleCustomEvent(329) && g_Camera.fixed_position.y == 900);
    assert(actor.action_values[0] == 720);
    assert(actor.HandleCustomEvent(330) && played_sound == 61);
    assert(actor.objects->Active().size() == 3 && actor.unknown_86c[0] == 1);
    CharacterObject* lower = actor.objects->Active().back();
    assert(lower->action == 981 && lower->position.y == 1000 && lower->parameters[2] == 1);
    actor.unknown_86c[1] = 1;
    g_BattleFrame = 4;
    assert(actor.HandleCustomEvent(330) && g_Camera.shake_amplitude == 5);
    assert(!g_Camera.fixed_position.y && actor.objects->Active().size() == 3);
    actor.unknown_86c[2] = 1;
    assert(!actor.HandleCustomEvent(330) && played_sound == 62);
    assert(g_Camera.shake_amplitude == 20);
    opponent.position.x = 700;
    assert(actor.HandleCustomEvent(337));
    opponent.position.x = 701;
    assert(!actor.HandleCustomEvent(337));
    g_Camera = Camera();
    g_BattleFrame = 0;
}

void TestYukariSequence() {
    Setup setup(kYukari);
    Performer<Yukari> actor(&setup);
    actor.skill_106_count = 2;
    actor.skill_111_count = 3;
    actor.scatter_timer = actor.scatter_delay = actor.target_timer = 7;
    actor.edge_timer = actor.edge_step = actor.ring_tick = 5;
    actor.ResetRound();
    assert(!actor.skill_106_count && !actor.skill_111_count);
    assert(!actor.scatter_timer && !actor.scatter_delay && !actor.target_timer);
    assert(!actor.edge_timer && !actor.edge_step && !actor.ring_tick);
    assert(!actor.HandleCustomEvent(155) && actor.action == 794);
    assert(actor.HandleCustomEvent(156));
    actor.sequence = 1;
    assert(!actor.HandleCustomEvent(156));
    actor.sequence = 2;
    assert(actor.HandleCustomEvent(156));
    actor.action = Character::kStoryIdle;
    assert(!actor.HandleCustomEvent(156));
}

void TestIkuEntrance() {
    Setup setup(kIku);
    Performer<Iku> actor(&setup);
    assert(!actor.HandleCustomEvent(130));
    assert(actor.position.x == 800 && actor.position.y == 640 && actor.action == 780);
    assert(actor.channels.red == 32 && actor.channels.green == 32 && actor.channels.blue == 32);
    assert(!actor.action_data[0] && actor.action_values[1] == 100);
    assert(!actor.HandleCustomEvent(131) && actor.action_data[0] == 1);
    assert(!actor.HandleCustomEvent(132) && actor.action_data[0] == 3);
    assert(!actor.HandleCustomEvent(134) && actor.action == 781);
    assert(actor.unknown_89c[2] == 32 && actor.objects->Active().size() == 1);
    assert(actor.objects->Active().front()->action == 995);
    assert(!actor.HandleCustomEvent(135) && actor.sequence == 1);
}

void TestStoryFallback() {
    Setup left(kYoumu), right(kRemilia);
    Performer<Youmu> actor(&left);
    Performer<Remilia> opponent(&right);
    actor.opponent = &opponent;
    actor.input.horizontal = 1;
    actor.input.vertical = -1;
    actor.input.buttons[5] = 4;
    actor.skill_commands = actor.movement_commands = 1;
    actor.counters[2] = 7;
    actor.counters[3] = 3;
    actor.action = Character::kFirstAttack;
    actor.cards = 0;
    actor.StoryInput();
    assert(!actor.input.horizontal && !actor.input.vertical && !actor.input.buttons[5]);
    assert(!actor.skill_commands && !actor.movement_commands);
    assert(actor.counters[2] == 6 && actor.counters[3] == 3);
    actor.action = Character::kFirstHit;
    actor.StoryInput();
    for (int i = 0; i < 5; ++i) {
        assert(!actor.counters[i]);
    }

    actor.cards = 1;
    actor.hand.resize(1);
    actor.action = Character::kStoryIdle;
    actor.hand[0].id = 247;
    actor.StoryInput();
    assert(!cpu_calls && actor.action == Character::kStoryIdle);
    actor.hand[0].id = 248;
    actor.StoryInput();
    assert(cpu_calls == 1 && actor.action == Character::kIdle);
    actor.action = Character::kFalling;
    actor.hand[0].id = 255;
    actor.StoryInput();
    assert(cpu_calls == 2 && actor.action == Character::kFalling);
}

void TestBossInput() {
    Setup setup(kNamazu);
    Performer<Namazu> boss(&setup);
    boss.input.horizontal = -1;
    boss.input.vertical = 1;
    boss.input.buttons[0] = 4;
    boss.action = Character::kStoryIdle;
    boss.counters[2] = 12;
    SeedRandom(123);
    unsigned int roll = RandomRange(1000);
    SeedRandom(123);
    boss.CpuInput();
    assert(boss.counters[2] == 11 && boss.counters[5] == roll);
    assert(boss.input.horizontal == -1 && boss.input.vertical == 1);
    assert(!boss.input.buttons[0]);
    // The hit response uses a remainder before drawing the next timer.
    boss.action = Character::kLastHit;
    SeedRandom(18);
    assert(RandomU32() % 100 <= 10);
    int direction = static_cast<int>(RandomRange(3)) - 1;
    roll = RandomRange(1000);
    SeedRandom(18);
    boss.CpuInput();
    assert(!boss.counters[2] && boss.counters[5] == roll);
    assert(boss.input.buttons[0] == 1 && boss.input.horizontal == direction);
    assert(boss.input.vertical == 1);
}

void TestBossPhase() {
    Setup left(kNamazu), right(kMarisa);
    Performer<Namazu> boss(&left);
    Performer<Marisa> opponent(&right);
    boss.opponent = &opponent;
    boss.flag_868 = false;
    opponent.hp = 1;
    boss.cards = 1;
    boss.hand.resize(1);
    boss.hand[0].id = 9;
    boss.StoryInput();
    assert(boss.action == 770 && boss.counters[3] == 1);

    // Crossing the next whole unit changes whether the decision consumes a roll.
    boss.action = Character::kStoryIdle;
    opponent.position.x = 400.75f;
    SeedRandom(123);
    boss.StoryInput();
    assert(boss.action == 731);
    boss.action = Character::kStoryIdle;
    opponent.position.x = 401;
    SeedRandom(123);
    boss.StoryInput();
    assert(boss.action == 730);
    assert(RandomRange(100) == 69);

    boss.hand[0].id = 12;
    boss.action = Character::kStoryIdle;
    boss.StoryInput();
    assert(boss.action == 740 && boss.counters[3] == 2);
    boss.action = Character::kStoryIdle;
    SeedRandom(123);
    boss.StoryInput();
    assert(boss.action == Character::kJump && boss.counters[3] == 1);
    assert(boss.story_jump_speed.x == 4 && boss.story_jump_gravity == 0.2f);

    boss.hand[0].id = 19;
    boss.action = Character::kStoryIdle;
    boss.counters[3] = 0;
    boss.StoryInput();
    assert(boss.action == 771 && boss.counters[3] == 1);
    boss.action = Character::kStoryIdle;
    boss.StoryInput();
    assert(boss.action == 750);
}

void TestStoryJump() {
    Setup left(kYoumu), right(kRemilia);
    Performer<Youmu> actor(&left);
    Performer<Remilia> opponent(&right);
    actor.opponent = &opponent;
    opponent.opponent = &actor;
    opponent.hp = actor.hp = 1;
    actor.position.x = 800;
    opponent.position.x = 700;
    actor.cards = 1;
    actor.hand.resize(1);
    actor.hand[0].id = 0;
    actor.counters[2] = actor.counters[3] = 0;
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[3] == 1);
    actor.StoryInput();
    assert(actor.action == 770);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.counters[3] == 2 && actor.direction == -1);
    assert(actor.story_jump_speed.x == 13 && actor.story_jump_speed.y == 12);
    assert(actor.story_jump_gravity == 0.5f);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 1);
    opponent.hp = 0;
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == Character::kStoryIdle && actor.counters[3] == 1);
    actor.counters[3] = 2;
    actor.StoryInput();
    assert(actor.counters[3] == 1);

    opponent.cards = 1;
    opponent.hand.resize(1);
    opponent.hand[0].id = 4;
    opponent.counters[2] = 0;
    opponent.counters[3] = 1;
    opponent.StoryInput();
    assert(opponent.action == 720 && opponent.counters[3] == 3);
    opponent.action = Character::kStoryIdle;
    opponent.StoryInput();
    assert(opponent.action == 721 && opponent.counters[3] == 1);
    opponent.action = Character::kStoryIdle;
    opponent.hand[0].id = 0;
    SeedRandom(123);
    opponent.StoryInput();
    assert(opponent.action == 701 && opponent.counters[3] == 2);
    assert(opponent.story_jump_speed.x == -5 && opponent.story_jump_speed.y == 17);
    assert(opponent.story_jump_gravity == 0.75f);
}

void TestReimuStoryInput() {
    Setup left(kReimu), right(kMarisa);
    Performer<Reimu> actor(&left);
    Performer<Marisa> opponent(&right);
    actor.opponent = &opponent;
    opponent.hp = 1;
    opponent.position.x = 900;
    actor.cards = 1;
    actor.hand.resize(1);
    actor.hand[0].id = 0;
    actor.flag_868 = false;
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[2] == 600 && actor.counters[3] == 1);
    actor.action = Character::kStoryIdle;
    actor.position.x = 640;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 702 && actor.story_jump_speed.x == 6 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[5] == 1);
    actor.action = Character::kStoryIdle;
    actor.position.x = 641;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 703 && actor.story_jump_speed.x == -6);
    actor.action = Character::kStoryIdle;
    actor.counters[5] = 3;
    actor.StoryInput();
    assert(actor.action == 711 && !actor.counters[5]);
    assert(actor.story_jump_speed.y == 20 && actor.story_jump_gravity == 0.5f);
    actor.action = Character::kStoryIdle;
    actor.hand[0].id = 15;
    actor.StoryInput();
    assert(actor.action == 740 && actor.counters[2] == 480);
}

#include "story_input_checks.h"

} // namespace

int main() {
    CharacterPatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 5;
    pattern.frames[0].width = pattern.frames[0].height = 32;
    pattern.loop = false;
    pattern.previous = pattern.next = 0;
    g_CommonCharacterPatterns[Character::kIdle] = &pattern;
    g_CommonCharacterPatterns[920] = &pattern;
    g_CommonCharacterPatterns[910] = &pattern;
    g_CommonCharacterPatterns[941] = &pattern;
    g_CommonCharacterPatterns[930] = &pattern;
    g_CommonCharacterPatterns[940] = &pattern;
    g_CommonCharacterPatterns[951] = &pattern;
    g_CommonCharacterPatterns[981] = &pattern;
    g_CommonCharacterPatterns[990] = &pattern;
    g_CommonCharacterPatterns[995] = &pattern;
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
    TestMirroredCues();
    TestMovingCamera();
    TestSanaeCues();
    TestBossInput();
    TestBossPhase();
    TestStoryFallback();
    TestStoryJump();
    TestSakuyaStoryInput();
    TestKomachiStoryInput();
    TestUtsuhoStoryInput();
    TestSanaeStoryInput();
    TestMarisaStoryInput();
    TestYuyukoStoryInput();
    TestUdongeStoryInput();
    TestSuwakoStoryInput();
    TestPatchouliStoryInput();
    TestAliceStoryInput();
    TestMeirinStoryInput();
    TestIkuStoryInput();
    TestTenshiStoryInput();
    TestSuikaStoryInput();
    TestReimuStoryInput();
    TestYukariSequence();
    TestPan<Iku>(kIku, true);
    TestIkuEntrance();
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
