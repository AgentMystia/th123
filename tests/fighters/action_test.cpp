#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"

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

#include <cstring>

// Use real fighter construction, animation dispatch, action initialization and
// sequence changes. No input, animation tick or visual trail runs in this test.
#define ACTION_FIXTURE(Fighter, Object)                                          \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                      \
    void Fighter::Update() { assert(false); }                                   \
    void Fighter::HandleInput() { assert(false); }                              \
    void Fighter::CpuInput() { assert(false); }                                 \
    void Fighter::StoryInput() { assert(false); }                               \
    bool Fighter::HandleCustomEvent(int) { assert(false); return false; }        \
    void Object::InitializeAction() { assert(attack_frame == frame_data); }      \
    void Object::Update() { assert(false); }

ACTION_FIXTURE(Alice, AliceObject)
ACTION_FIXTURE(Aya, AyaObject)
ACTION_FIXTURE(Chirno, ChirnoObject)
ACTION_FIXTURE(Iku, IkuObject)
ACTION_FIXTURE(Komachi, KomachiObject)
ACTION_FIXTURE(Marisa, MarisaObject)
ACTION_FIXTURE(Meirin, MeirinObject)
ACTION_FIXTURE(Namazu, NamazuObject)
ACTION_FIXTURE(Patchouli, PatchouliObject)
ACTION_FIXTURE(Reimu, ReimuObject)
ACTION_FIXTURE(Remilia, RemiliaObject)
ACTION_FIXTURE(Sakuya, SakuyaObject)
ACTION_FIXTURE(Sanae, SanaeObject)
ACTION_FIXTURE(Suika, SuikaObject)
ACTION_FIXTURE(Suwako, SuwakoObject)
ACTION_FIXTURE(Tenshi, TenshiObject)
ACTION_FIXTURE(Udonge, UdongeObject)
ACTION_FIXTURE(Utsuho, UtsuhoObject)
ACTION_FIXTURE(Youmu, YoumuObject)
ACTION_FIXTURE(Yukari, YukariObject)
ACTION_FIXTURE(Yuyuko, YuyukoObject)
#undef ACTION_FIXTURE

void Utsuho::Draw() { assert(false); }
void AttackObject::DrawCollision() { assert(false); }
ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }

// Story-card presentation is checked independently in the battle tests.
static int story_card_duration;
static bool captured_at_display;
void Character::ShowStoryCard(int duration) {
    captured_at_display = story_card_captured;
    story_card_duration = duration;
}

static ResourceHandle played_sound;
void SoundManager::Play(ResourceHandle id) { played_sound = id; }
ResourceHandle SoundManager::Load(const char*) { assert(false); return 0; }

namespace {

struct Setup : public PlayerInfo {
    explicit Setup(int id) {
        character = id;
        player_index = palette = 0;
        controller = 0;
        control_mode = 0;
    }
};

void Prepare(CharacterEx& fighter) {
    std::memset(fighter.sounds, 0, sizeof(ResourceHandle) * Character::kSoundCount);
    fighter.opponent = &fighter;
    fighter.ResetRound();
    assert(fighter.action == Character::kIdle);
    assert(fighter.frame == 0 && fighter.duration == 5);
    assert(fighter.attack_frame == fighter.frame_data);
}

void CheckMovement(CharacterEx& fighter, float forward, float back) {
    fighter.SetAction(Character::kWalkForward);
    assert(fighter.speed.x == forward);
    fighter.SetAction(Character::kWalkBack);
    assert(fighter.speed.x == back);
    // The idle action uses the shared initializer.
    fighter.SetAction(Character::kIdle);
    assert(fighter.speed.x == 0 && fighter.gravity.y == 0);
}

void CheckFlight(CharacterEx& fighter, int id, float speed, float center_y) {
    fighter.scale.x = 2;
    fighter.rotation.z = 30;
    fighter.action_data[3] = 5;
    fighter.action_values[4] = -15;
    fighter.speed.x = 8;
    fighter.speed.y = -3;
    fighter.SetAction(static_cast<short>(id));
    assert(fighter.scale.x == 1 && !fighter.rotation.z);
    assert(!fighter.speed.x && !fighter.speed.y && fighter.gravity.y == 0.6f);
    assert(!fighter.center.x && fighter.center.y == center_y);
    assert(fighter.action_values[0] == speed && !fighter.action_values[4]);
    assert(!fighter.action_data[3]);
}

void CheckGroundAttack(CharacterEx& fighter) {
    fighter.speed.x = 7;
    fighter.speed.y = 3;
    fighter.preserve_speed = true;
    fighter.collision = AttackObject::kBlocked;
    fighter.collision_limit = 0;
    fighter.SetAction(300);
    assert(fighter.collision == AttackObject::kNoContact && fighter.collision_limit == 1);
    assert(fighter.speed.x == 7 && fighter.speed.y == 3);
    fighter.preserve_speed = false;
    fighter.SetAction(300);
    assert(!fighter.speed.x && !fighter.speed.y);
}

void MarkCounters(CharacterEx& fighter) {
    for (int i = 0; i < 5; ++i) {
        fighter.action_data[i] = static_cast<short>(100 + i);
    }
}

// Replace rendering with a log of the last effect created by an action.
struct EffectTrace : CEffectManager<EffectObject> {
    EffectTrace() : previous(g_EffectManager), calls(0) { g_EffectManager = this; }
    virtual ~EffectTrace() { g_EffectManager = previous; }

    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        ++calls;
        last_id = id;
        last_x = x;
        last_y = y;
        last_direction = direction;
        last_layer = layer;
        last_owner = owner;
        return 0;
    }

    void Check(AnimationObject& owner, int id, float x, float y, int layer) const {
        assert(calls && last_id == id && last_owner == &owner);
        assert(last_x == x && last_y == y);
        assert(last_direction == owner.direction && last_layer == layer);
    }

    IEffectManager* previous;
    int calls;
    int last_id;
    float last_x;
    float last_y;
    char last_direction;
    char last_layer;
    AnimationObject* last_owner;
};

template <class Fighter>
struct SequenceTrace : public Fighter {
    explicit SequenceTrace(PlayerInfo* player) : Fighter(player), count(0) {}

    using Fighter::SetSequence;
    virtual void SetSequence(short index) {
        assert(count < 2);
        visits[count++] = index;
        Fighter::SetSequence(index);
    }

    short visits[2];
    int count;
};

void Run(void (*test)()) {
    capture = Capture();
    played_sound = 0;
    story_card_duration = 0;
    captured_at_display = false;
    SeedRandom(5489);
    test();
}

} // namespace

#include "actions/alice.h"
#include "actions/aya.h"
#include "actions/chirno.h"
#include "actions/iku.h"
#include "actions/komachi.h"
#include "actions/marisa.h"
#include "actions/meirin.h"
#include "actions/namazu.h"
#include "actions/patchouli.h"
#include "actions/reimu.h"
#include "actions/remilia.h"
#include "actions/sakuya.h"
#include "actions/sanae.h"
#include "actions/suika.h"
#include "actions/suwako.h"
#include "actions/tenshi.h"
#include "actions/udonge.h"
#include "actions/utsuho.h"
#include "actions/youmu.h"
#include "actions/yukari.h"
#include "actions/yuyuko.h"

int main() {
    // Linked single-frame sequences make a sequence change observable
    // through the active frame and duration, without loading a pattern file.
    const int count = 5;
    CharacterPatternData patterns[count];
    for (int i = 0; i < count; ++i) {
        patterns[i].frames.resize(1);
        patterns[i].frames.front().duration = static_cast<short>(5 + i);
        patterns[i].loop = false;
        patterns[i].previous = i ? &patterns[i - 1] : 0;
        patterns[i].next = i + 1 < count ? &patterns[i + 1] : 0;
    }
    const int ids[] = {
        0, 4, 5, 11, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 70, 76,
        77, 89, 98, 99, 214, 216, 217, 300, 301, 304, 305, 308, 309, 310, 321, 330, 400, 404,
        408, 414, 415, 416, 418, 420, 430, 500, 501, 502, 503, 504, 507, 510, 511, 514, 520,
        521, 525, 526, 527, 530, 531, 540, 542, 545, 546, 547, 550, 551, 552, 560, 561, 562,
        565, 566, 567, 570, 571, 600, 602, 603, 604, 608, 609, 610, 615, 651, 657, 700, 720,
        721, 730, 731, 732, 733, 740, 750, 760, 797, 798, 816, 820, 821, 848, 853, 899, 940,
        951, 970, 990, 996, 999, 1201, 1202
    };
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
        g_CommonCharacterPatterns[ids[i]] = &patterns[0];
    }
    g_CommonCharacterTextures.push_back(111);
    Run(TestAlice);
    Run(TestAya);
    Run(TestChirno);
    Run(TestIku);
    Run(TestKomachi);
    Run(TestMarisa);
    Run(TestMeirin);
    Run(TestNamazu);
    Run(TestPatchouli);
    Run(TestReimu);
    Run(TestRemilia);
    Run(TestSakuya);
    Run(TestSanae);
    Run(TestSuika);
    Run(TestSuwako);
    Run(TestTenshi);
    Run(TestUdonge);
    Run(TestUtsuho);
    Run(TestYoumu);
    Run(TestYukari);
    Run(TestYuyuko);
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
