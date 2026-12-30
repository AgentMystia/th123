#include "action_fixture.h"
#include "../battle/manager_stub.h"
#include "../support/hud_design.h"

#include "core/sound.h"
#include "fighters/reimu.h"
#include "fighters/alice.h"
#include "fighters/aya.h"
#include "fighters/sanae.h"
#include "fighters/komachi.h"
#include "fighters/yuyuko.h"
#include "fighters/suika.h"
#include "fighters/sakuya.h"
#include "fighters/patchouli.h"
#include "fighters/yukari.h"
#include "fighters/udonge.h"
#include "fighters/iku.h"
#include "fighters/tenshi.h"
#include "fighters/chirno.h"
#include "fighters/suwako.h"
#include "fighters/utsuho.h"
#include "fighters/remilia.h"
#include "fighters/marisa.h"
#include "fighters/meirin.h"
#include "fighters/namazu.h"
#include "fighters/youmu.h"
#include "input/profile.h"
#include "sound/track.h"
#include "input/progress.h"

#include <cstring>
#include <string>

// Exercise the player's update and real animation callbacks with synthetic
// frames. The companion's own animation and input are independent.
#define UPDATE_FIXTURE(Fighter, Object)                                         \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                     \
    void Fighter::HandleInput() { assert(false); }                              \
    void Fighter::CpuInput() { assert(false); }                                 \
    void Fighter::StoryInput() { assert(false); }                               \
    bool Fighter::HandleCustomEvent(int) { assert(false); return false; }       \
    void Object::InitializeAction() { assert(attack_frame == frame_data); }     \
    void Object::Update() { assert(false); }

UPDATE_FIXTURE(Reimu, ReimuObject)
UPDATE_FIXTURE(Alice, AliceObject)
UPDATE_FIXTURE(Aya, AyaObject)
UPDATE_FIXTURE(Sanae, SanaeObject)
UPDATE_FIXTURE(Komachi, KomachiObject)
UPDATE_FIXTURE(Yuyuko, YuyukoObject)
UPDATE_FIXTURE(Suika, SuikaObject)
UPDATE_FIXTURE(Sakuya, SakuyaObject)
UPDATE_FIXTURE(Patchouli, PatchouliObject)
UPDATE_FIXTURE(Yukari, YukariObject)
UPDATE_FIXTURE(Udonge, UdongeObject)
UPDATE_FIXTURE(Iku, IkuObject)
UPDATE_FIXTURE(Tenshi, TenshiObject)
UPDATE_FIXTURE(Chirno, ChirnoObject)
UPDATE_FIXTURE(Suwako, SuwakoObject)
UPDATE_FIXTURE(Utsuho, UtsuhoObject)
UPDATE_FIXTURE(Remilia, RemiliaObject)
UPDATE_FIXTURE(Marisa, MarisaObject)
UPDATE_FIXTURE(Meirin, MeirinObject)
UPDATE_FIXTURE(Namazu, NamazuObject)
UPDATE_FIXTURE(Youmu, YoumuObject)

#undef UPDATE_FIXTURE

void Utsuho::Draw() { assert(false); }

namespace {

bool allow_stage_track_fade;
int stage_track_fade_calls;
int stage_track_fade_duration;
int stage_track_fade_percent;

bool allow_stage_track_play;
int stage_track_play_calls;
std::string stage_track_path;

unsigned int current_track_key;

} // namespace

void FadeStageTrack(int duration, int percent) {
    assert(allow_stage_track_fade);
    ++stage_track_fade_calls;
    stage_track_fade_duration = duration;
    stage_track_fade_percent = percent;
}

void PlayStageTrack(const char* path) {
    assert(allow_stage_track_play && path);
    ++stage_track_play_calls;
    stage_track_path = path;
}

unsigned int CurrentTrackKey() {
    return current_track_key;
}

std::map<unsigned int, short> g_TrackLabels;
PlayerProfile* Profile(int) { assert(false); return 0; }

CBattleManagerBase* g_BattleManager;

namespace {

class TestBattle : public ManagerStub<CBattleManagerBase> {
public:
    virtual void Load(MatchSetup*) { assert(false); }
};

class TestHud : public CInfoManagerBase {
public:
    virtual void Initialize() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Render() { assert(false); }
    virtual void CreateSpiritEffect(int, int, int) { assert(false); }
};

struct Impact {
    AttackObject* attacker;
    Character* target;
    int base_damage;
    int hits;
    int rate;
    bool scale;
} impact;

} // namespace

void CBattleManagerBase::ApplyDamage(AttackObject* attacker, Character* target, int base_damage,
                                     int rate, short hits, bool scale) {
    assert(this == g_BattleManager && impact.attacker == attacker && impact.target == target);
    impact.hits += hits;
    impact.base_damage = base_damage;
    impact.rate = rate;
    impact.scale = scale;
}

GameProgress* GetGameProgress() { assert(false); return 0; }
void GameProgress::RecordStoryCard(int, int, int) { assert(false); }
void GameProgress::CompleteStoryCard(int, int, int, int) { assert(false); }
void Character::RemoveTopCard() { assert(false); }

namespace {

// Enter a frame by advancing its predecessor, so action callbacks observe
// the same sequence and frame counters as in the normal animation loop.
void BeforeNextFrame(Character& fighter, int frame) {
    fighter.SetFrame(frame - 1);
    fighter.frame_time = fighter.duration - 1;
}

void BeforeNextSequence(Character& fighter, int sequence) {
    fighter.SetSequence(sequence - 1);
    fighter.SetFrame(15);
    fighter.frame_time = fighter.duration - 1;
}

// A looping pattern wraps the frame without restarting the sequence timer.
void LoopJump(CharacterEx& fighter) {
    fighter.SetAction(Character::kJumpForward);
    fighter.SetSequence(1);
    fighter.SetFrame(15);
    fighter.pattern->loop = true;
    fighter.frame_time = fighter.duration - 1;
    fighter.sequence_time = 79;
    fighter.position.y = 100;
    fighter.speed.x = 3;
    fighter.speed.y = 7;
    fighter.gravity.y = 0.5f;
    fighter.horizontal_scale = 1;
    fighter.speed_bonus = 0;
    fighter.preserve_speed = true;
    fighter.Update();
    fighter.pattern->loop = false;
    assert(fighter.sequence == 1 && fighter.sequence_time == 80);
    assert(!fighter.frame && !fighter.frame_time);
}

} // namespace

#include "reimu_update_checks.h"
#include "alice_update_checks.h"
#include "aya_update_checks.h"
#include "sanae_update_checks.h"
#include "komachi_update_checks.h"
#include "yuyuko_update_checks.h"
#include "suika_update_checks.h"
#include "sakuya_update_checks.h"
#include "patchouli_update_checks.h"
#include "yukari_update_checks.h"
#include "udonge_update_checks.h"
#include "iku_update_checks.h"
#include "tenshi_update_checks.h"
#include "chirno_update_checks.h"
#include "suwako_update_checks.h"
#include "utsuho_update_checks.h"
#include "remilia_update_checks.h"
#include "marisa_update_checks.h"
#include "meirin_update_checks.h"
#include "namazu_update_checks.h"
#include "youmu_update_checks.h"

int main() {
    // Deliberately synthetic sequences allow both ordinary frame advances
    // and sequence transitions without relying on a resource file.
    const int count = 16;
    CharacterPatternData patterns[count];
    for (int i = 0; i < count; ++i) {
        patterns[i].frames.resize(16);
        for (int j = 0; j < 16; ++j) {
            patterns[i].frames[j].duration = 5;
        }
        patterns[i].loop = false;
        patterns[i].previous = i ? &patterns[i - 1] : 0;
        // The last sequence links back to the first.
        patterns[i].next = &patterns[(i + 1) % count];
    }
    for (int id = 0; id < 1300; ++id) {
        g_CommonCharacterPatterns[id] = patterns;
    }
    g_CommonCharacterTextures.push_back(111);
    SeedRandom(5489);
    TestYoumuUpdate();
    TestAliceUpdate();
    TestAyaUpdate();
    TestSanaeUpdate();
    TestKomachiUpdate();
    TestYuyukoUpdate();
    TestSuikaUpdate();
    TestSakuyaUpdate();
    TestPatchouliUpdate();
    TestYukariUpdate();
    TestUdongeUpdate();
    TestIkuUpdate();
    TestTenshiUpdate();
    TestChirnoUpdate();
    TestSuwakoUpdate();
    TestUtsuhoUpdate();
    TestRemiliaUpdate();
    TestMarisaUpdate();
    TestMeirinUpdate();
    TestNamazuUpdate();
    TestReimuUpdate();
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
