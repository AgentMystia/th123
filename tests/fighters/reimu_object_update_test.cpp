#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/reimu.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<ReimuObject>::~CHandleManagerEx();
void Reimu::Update() { assert(false); }
void Reimu::InitializeAction() { assert(false); }
void Reimu::HandleInput() { assert(false); }
void Reimu::CpuInput() { assert(false); }
void Reimu::StoryInput() { assert(false); }
bool Reimu::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Reimu, ReimuObject> Fixture;

// Start through the real action initializer, then hold the synthetic frame
// for the duration of a test unless it needs an animation transition.
ReimuObject& Hold(Reimu& actor, short action, int sequence, float angle = 0,
                  float speed = 4, float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    ReimuObject& object = CreateAtTestPoint<ReimuObject>(actor, action, args, 1);
    object.duration = 1000;
    return object;
}

void TestShot(Fixture& test) {
    ReimuObject& shot = Hold(test.actor, 800, 0);
    shot.Update();
    assert(shot.trail && shot.collision_limit == 1 && shot.action_data[0] == 1);
    assert(shot.speed.x == 4.2f && shot.position.x == 104.2f && shot.position.y == 60);
    shot.collision = AttackObject::kBlocked;
    shot.Update();
    assert(!shot.trail && !shot.speed.x && !shot.speed.y);
    assert(shot.sequence == 1 && !shot.sequence_time && test.pool.Active().size() == 2);
    CharacterObject* flash = test.pool.Active().back();
    assert(flash->action == 800 && flash->sequence == 2 && flash->position.x == shot.position.x);
    shot.duration = 1000;
    shot.channels.alpha = 5;
    shot.Update();
    assert(!shot.channels.alpha && shot.lifetime && shot.sequence_time == 1);
    shot.Update();
    assert(!shot.lifetime && shot.sequence_time == 1);

    ReimuObject& lost = Hold(test.actor, 800, 0);
    lost.collision = AttackObject::kClashCanceled;
    lost.Update();
    assert(!lost.lifetime && !lost.trail && !lost.sequence_time);
}

void TestHomingShot(Fixture& test) {
    Reimu& actor = test.actor;
    ReimuObject& plain = Hold(actor, 801, 1);
    plain.Update();
    assert(plain.action_data[4] && plain.parameters[1] == 4.35f && plain.collision_limit == 3);
    ReimuObject& charged = Hold(actor, 801, 1, 0, 4, 1);
    charged.sequence_time = 1;
    charged.Update();
    assert(!charged.action_data[4] && charged.collision_limit == 6);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    // A trail spark still passes through the four-parameter initializer.
    charged.sequence_time = 5;
    charged.Update();
    CharacterObject* spark = test.pool.Active().back();
    assert(spark->action == 801 && spark->sequence == 3 && !spark->parameters[3]);
    assert(spark->collision_limit == 3);
#endif
    charged.collision = AttackObject::kClashLost;
    charged.Update();
    assert(!charged.collision_limit && charged.sequence == 2);
}

void TestHomingSeal(Fixture& test) {
    Reimu& actor = test.actor;
    actor.sounds[26] = 77;
    ReimuObject& seal = Hold(actor, 810, 1, 0, 3);
    seal.Update();
    assert(seal.position.x == 101.5f && !seal.action_data[0]);
    for (int i = 0; i < 15; ++i) {
        seal.Update();
    }
    assert(seal.sequence == 1 && seal.action_data[0] == 15 && !seal.parameters[1]);
    seal.Update();
    assert(seal.sequence == 2 && !seal.sequence_time && played_sound == 77);
    seal.Update();
    assert(seal.parameters[1] == 0.75f && test.pool.Active().size() == 2);
    assert(test.pool.Active().back()->sequence == 4);
}

void TestSplit(Fixture& test) {
    Reimu& actor = test.actor;
    actor.sounds[20] = 44;
    const int counts[] = {6, 6, 8, 8, 10};
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[8] = static_cast<char>(level);
        ReimuObject& seal = Hold(actor, 812, 1, 27, 1);
        seal.action_data[0] = 3;
        seal.sequence_time = 1;
        seal.Update();
        assert(!seal.lifetime && played_sound == 44);
        assert(test.pool.Active().size() == counts[level] + 2);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        assert((*++it)->sequence == 3);
        for (int j = 0; j < counts[level]; ++j) {
            CharacterObject* ray = *++it;
            assert(ray->action == 812 && ray->sequence == 2 && ray->parameters[0] == 27);
            assert(ray->parameters[3] == 27 + j * (360 / counts[level]));
            assert(ray->action_values[0] == 13);
        }
        test.pool.ClearObjects();
    }
}

void TestNeedles(Fixture& test) {
    ReimuObject& plain = Hold(test.actor, 804, 0);
    plain.Update();
    assert(plain.trail && plain.position.x == 135 && plain.speed.x == 35);
    plain.collision = AttackObject::kBlocked;
    plain.Update();
    assert(!plain.trail && plain.sequence == 2 && !plain.collision_limit);
    assert(plain.position.x == 135 && plain.channels.alpha == 250);
    ReimuObject& piercing = Hold(test.actor, 804, 1);
    piercing.collision = AttackObject::kBlocked;
    for (int i = 0; i < 4; ++i) {
        piercing.Update();
    }
    assert(piercing.trail && !piercing.collision && !piercing.action_data[0]);
    assert(piercing.position.x == 108 && piercing.sequence == 1);
    piercing.collision_limit = 0;
    piercing.collision = AttackObject::kClashLost;
    piercing.Update();
    assert(!piercing.trail && piercing.sequence == 2);
}

void TestRisingRing(Fixture& test) {
    ReimuObject& ring = Hold(test.actor, 808, 0);
    ring.sequence_time = 5;
    ring.Update();
    assert(test.pool.Active().size() == 3 && ring.position.y == 65 && ring.rotation.z == 5);
    CharacterObject* copy = test.pool.Active().back();
    assert(copy->action == 808 && copy->sequence == 1 && copy->position.y == 140);
    copy->duration = 1000;
    copy->sequence_time = 11;
    copy->channels.alpha = 30;
    copy->Update();
    assert(!copy->collision_limit && copy->channels.alpha == 15 && copy->position.y == 143);
    copy->Update();
    assert(!copy->lifetime && copy->position.y == 143);
}

void TestAttachedSeal(Fixture& test) {
    test.actor.skill_levels[4] = 4;
    ReimuObject& seal = Hold(test.actor, 811, 0);
    assert(seal.collision_limit == 8 && seal.linked_children.size() == 1);
    ReimuObject& glow = *seal.linked_children.front();
    seal.parameters[0] = 27;
    seal.position.x = 321;
    glow.Update();
    assert(glow.lifetime && glow.position.x == 321 && glow.rotation.z == 27);
    seal.SetSequence(2);
    glow.Update();
    assert(!glow.lifetime);
    ReimuObject& orphan = Hold(test.actor, 811, 1);
    orphan.Update();
    assert(!orphan.linked_parent && !orphan.lifetime);
}

void TestTrap(Fixture& test) {
    Reimu& actor = test.actor;
    actor.skill_levels[9] = 1;
    actor.position.x = 220;
    actor.position.y = 70;
    actor.sounds[16] = 54;
    ReimuObject& trap = Hold(actor, 817, 0);
    ReimuObject& ring = *trap.linked_children.front();
    trap.sequence_time = 29;
    trap.Update();
    assert(trap.sequence_time == 30 && trap.linked_children.size() == 1);
    // The contact box includes both boundary coordinates.
    trap.Update();
    assert(trap.sequence == 6 && !trap.sequence_time && trap.linked_children.size() == 16);
    ring.Update();
    assert(!ring.lifetime);
    std::list<ReimuObject*>::iterator it = trap.linked_children.begin();
    ReimuObject& pillar = **++it;
    assert(pillar.sequence == 4 && pillar.collision_limit == 5);
    for (++it; it != trap.linked_children.end(); ++it) {
        assert((*it)->sequence == 8 && (*it)->parameters[1] >= 15 && (*it)->parameters[1] < 40);
    }
    trap.duration = 1000;
    trap.sequence_time = 20;
    trap.Update();
    assert(played_sound == 54 && test.pool.Active().back()->sequence == 1);
    trap.sequence_time = 40;
    trap.Update();
    assert(trap.action_data[0] == 1 && trap.channels.alpha == 255);
    pillar.Update();
    assert(!pillar.collision_limit && pillar.channels.alpha == 245);
    trap.sequence_time = 55;
    trap.Update();
    assert(trap.channels.alpha == 235 && trap.channels.green == 235 && trap.channels.red == 235);
    trap.channels.alpha = 19;
    trap.Update();
    assert(!trap.lifetime && trap.sequence_time == 56);
}

void TestSlidingTrap(Fixture& test) {
    Reimu& actor = test.actor;
    actor.skill_levels[9] = 1;
    ReimuObject& trap = Hold(actor, 817, 9, 0, 1);
    trap.sequence_time = 17;
    trap.Update();
    assert(trap.speed.x == 0.5f && trap.position.x == 100.5f);
    trap.Update();
    assert(!trap.speed.x && trap.position.x == 100.5f);
    trap.sequence_time = 239;
    trap.Update();
    assert(trap.lifetime && trap.sequence_time == 240);
    trap.Update();
    assert(!trap.lifetime && trap.sequence_time == 240);
    actor.action = 531;
    actor.sequence = 0;
    ReimuObject& replaced = Hold(actor, 817, 0);
    replaced.Update();
    assert(!replaced.lifetime && !replaced.sequence_time);

    ReimuObject& glow = Hold(actor, 817, 1);
    glow.channels.red = 20;
    glow.Update();
    assert(!glow.channels.red && glow.channels.green == 235 && glow.channels.alpha == 255);
    glow.Update();
    assert(!glow.channels.green && glow.channels.alpha == 235);
}

void TestOrb(Fixture& test) {
    Reimu& actor = test.actor;
    actor.skill_levels[10] = 4;
    ReimuObject& orb = Hold(actor, 822, 0, 0, 1, 90);
    orb.sequence_time = 15;
    orb.Update();
    assert(!orb.collision_limit && orb.parameters[1] == 0.85f);
    actor.hp = 0;
    orb.Update();
    assert(!orb.lifetime && test.pool.Active().size() == 3);
    assert(test.pool.Active().back()->sequence == 3);
    // The vertical minimum tests horizontal speed.
    ReimuObject& piece = Hold(actor, 822, 5);
    piece.speed.y = 4;
    piece.Update();
    assert(piece.speed.y == 1 && piece.position.y == 61);
}

void TestKickAndDash(Fixture& test) {
    Reimu& actor = test.actor;
    actor.action = 565;
    actor.sequence = 1;
    actor.hit_stop = 1;
    ReimuObject& kick = Hold(actor, 825, 0);
    ReimuObject& ring = Hold(actor, 826, 0);
    kick.Update();
    ring.Update();
    assert(kick.position.x == actor.position.x && !kick.sequence_time);
    assert(ring.position.x == actor.position.x && ring.sequence_time == 1);
    actor.hit_stop = 0;
    actor.sequence = 2;
    ring.Update();
    assert(ring.sequence == 2 && !ring.sequence_time);
    actor.action = 574;
    kick.Update();
    assert(!kick.lifetime);
    ReimuObject& dash = Hold(actor, 827, 2);
    dash.collision = AttackObject::kHitContact;
    dash.action_data[0] = 6;
    dash.Update();
    assert(dash.position.x == actor.position.x && !dash.collision && !dash.action_data[0]);
    actor.action = 575;
    dash.Update();
    assert(dash.sequence == 3 && !dash.sequence_time);
}

void TestHeldSpell(Fixture& test) {
    Reimu& actor = test.actor;
    actor.action = 609;
    actor.sequence = 1;
    actor.action_data[4] = 0;
    ReimuObject& spell = Hold(actor, 852, 0);
    spell.Update();
    assert(spell.position.x == 628 && spell.position.y == 153 && spell.rotation.z == -2);
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 3);
    assert(!actor.action_data[4]);
    actor.sequence = 2;
    spell.Update();
    assert(spell.sequence == 2 && !spell.sequence_time && spell.scale.x == 3);
    assert(actor.action_data[4] == 1);
    spell.Update();
    assert(spell.channels.alpha == 240 && spell.scale.y == 2.4f);

    actor.sequence = 0;
    ReimuObject& spent = Hold(actor, 852, 1);
    spent.collision_limit = 0;
    spent.Update();
    assert(spent.sequence == 2);
    actor.action = 0;
    ReimuObject& interrupted = Hold(actor, 852, 0);
    interrupted.Update();
    assert(interrupted.sequence == 2 && interrupted.position.x == 100);
}

void TestSealFlash(Fixture& test) {
    ReimuObject& seal = Hold(test.actor, 854, 0);
    seal.Update();
    assert(seal.scale.x == 0.125f && seal.scale.y == 0.125f);
    CharacterObject& flash = *test.pool.Active().back();
    assert(flash.sequence == 3 && flash.parameters[0] == 3);
    flash.Update();
    assert(flash.channels.alpha == 225 && flash.channels.red == 225);
    assert(flash.channels.green == 225 && flash.channels.blue == 255);
    seal.SetSequence(1);
    seal.duration = 1000;
    seal.sequence_time = 299;
    seal.Update();
    assert(seal.sequence == 1 && seal.sequence_time == 300);
    seal.Update();
    assert(seal.sequence == 2 && !seal.sequence_time);
    seal.channels.alpha = 20;
    seal.Update();
    assert(!seal.lifetime && !seal.sequence_time);
}

void TestFantasyMarker(Fixture& test) {
    Reimu& actor = test.actor;
    actor.fantasy_hits = 3;
    actor.fantasy_time = 30;
    actor.sounds[23] = 61;
    ReimuObject& marker = Hold(actor, 869, 0, 0, 20, 3);
    marker.Update();
    assert(marker.position.x == 420 && marker.position.y == 160 && marker.parameters[1] == 30);
    assert(!marker.action_data[0] && marker.linked_children.empty());
    actor.fantasy_hits = 4;
    marker.Update();
    assert(marker.action_data[0] == 1 && marker.linked_children.size() == 1 && played_sound == 61);
    assert(test.pool.Active().size() == 3 && test.pool.Active().back()->sequence == 2);
    ReimuObject& light = *marker.linked_children.front();
    light.Update();
    assert(light.position.x == marker.position.x && light.position.y == marker.position.y);
    assert(light.channels.alpha == light.channels.red && light.channels.green == light.channels.red);
    actor.action = 669;
    actor.sequence = 1;
    actor.fantasy_time = 0;
    marker.Update();
    assert(marker.lifetime && marker.action_values[0] == 0.25f);
    actor.sequence = 2;
    marker.Update();
    assert(!marker.lifetime && test.pool.Active().size() == 4);
    actor.action = 0;
    ReimuObject& timeout = Hold(actor, 869, 0, 0, 20, 6);
    timeout.Update();
    assert(!timeout.lifetime && !timeout.action_data[0]);
}

void TestStorySeal(Fixture& test) {
    const int release[] = {2, 2, 5, 6};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        ReimuObject& seal = Hold(test.actor, 900, 0, 0, 1, 40);
        seal.sequence_time = 40;
        seal.Update();
        assert(!seal.lifetime && test.pool.Active().size() == 4);
        std::list<CharacterObject*>::const_iterator it = test.pool.Active().begin();
        assert((*++it)->sequence == 1);
        CharacterObject* field = *++it;
        assert(field->sequence == release[i] && field->action_data[0] == 180 + i * 60);
        assert(field->collision_limit == 8 && (*++it)->sequence == 3);
        field->duration = 1000;
        field->sequence_time = field->action_data[0];
        field->Update();
        assert(field->action_data[2] == 1 && !field->collision_limit);
        test.pool.ClearObjects();
    }
}

void TestStoryDebris(Fixture& test) {
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        ReimuObject& piece = Hold(test.actor, 922, i);
        int delay = piece.action_data[1];
        assert(delay >= (i + 1) * 20 && delay < (i + 1) * 40);
        piece.sequence_time = delay - 1;
        piece.Update();
        assert(piece.collision_limit && piece.position.x == 104);
        piece.Update();
        assert(!piece.collision_limit && piece.position.x == 108 && piece.parameters[1] == 1);
        piece.Update();
        assert(piece.position.x == 109 && piece.channels.alpha == 245);
        piece.position.x = kStageWidth;
        piece.Update();
        assert(!piece.lifetime && piece.position.x == kStageWidth + 1);
    }
}

void TestBarrier(Fixture& test) {
    const int resistance[] = {500, 1000, 1100, 1200};
    Reimu& actor = test.actor;
    actor.action = 740;
    actor.accumulated_damage = 0;
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        ReimuObject& copy = Hold(actor, 930, 3, 0, 3);
        copy.hp = static_cast<short>(-resistance[i]);
        copy.Update();
        assert(copy.position.x == 103 && copy.lifetime && copy.sequence_time == 1);
        --copy.hp;
        copy.Update();
        assert(!copy.lifetime && actor.accumulated_damage == i * 400 + 200);
        ReimuObject& core = Hold(actor, 930, 0);
        core.hp = copy.hp;
        core.Update();
        assert(!core.lifetime && actor.accumulated_damage == i * 400 + 400);
        ReimuObject& empty = Hold(actor, 930, 3);
        empty.collision_limit = 0;
        empty.Update();
        assert(empty.sequence == 2 && !empty.sequence_time);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = 4;
    ReimuObject& invalid = Hold(actor, 930, 3);
    invalid.Update();
    assert(!invalid.lifetime && !invalid.sequence_time);
#endif
}

void TestBarrierRelease(Fixture& test) {
    Reimu& actor = test.actor;
    actor.action = 740;
    actor.sequence = 3;
    actor.frame = 8;
    actor.sounds[12] = 70;
    CharacterFrameData frame;
    frame.effect_x = 11;
    frame.effect_y = -17;
    CharacterFrameData* saved = actor.attack_frame;
    actor.attack_frame = &frame;
    const int copies[] = {0, 0, 2, 4};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        ReimuObject& barrier = Hold(actor, 930, 0);
        barrier.Update();
        assert(barrier.position.x == 411 && barrier.position.y == 77);
        assert(barrier.action_data[0] == 1 && played_sound == 70);
        assert(test.pool.Active().size() == 1 + copies[i]);
        std::list<CharacterObject*>::const_iterator it = test.pool.Active().begin();
        for (int j = 0; j < copies[i]; ++j) {
            CharacterObject* copy = *++it;
            assert(copy->action == 930 && copy->sequence == 3);
            float delta = (j < 2 ? 30.0f : 60.0f) * (j % 2 ? -1 : 1);
            assert(copy->parameters[0] == barrier.parameters[0] + delta);
        }
        test.pool.ClearObjects();
    }
    actor.attack_frame = saved;
}

void TestGather(Fixture& test) {
    Reimu& actor = test.actor;
    CharacterFrameData frame;
    frame.effect_x = 5;
    frame.effect_y = -8;
    CharacterFrameData* saved = actor.attack_frame;
    actor.attack_frame = &frame;
    ReimuObject& light = Hold(actor, 970, 0, 0, 20);
    actor.attack_frame = saved;
    actor.position.x += 10;
    light.channels.alpha = 240;
    light.Update();
    assert(light.position.x == 424 && light.position.y == 68);
    assert(light.channels.alpha == 255 && !light.action_data[0]);
    light.Update();
    assert(light.channels.alpha == 250 && light.action_data[0] == 2);
    assert(light.action_data[1] == 1);
    ReimuObject& spark = Hold(actor, 971, 0);
    spark.sequence_time = 19;
    spark.channels.alpha = 5;
    spark.Update();
    assert(spark.channels.alpha == 5 && spark.position.y == 60.25f);
    spark.Update();
    assert(!spark.channels.alpha && spark.position.y == 60.75f);
    spark.Update();
    assert(!spark.lifetime && spark.position.y == 60.75f);
}

void TestEntrance(Fixture& test) {
    Reimu& actor = test.actor;
    actor.unknown_86c[0] = 0;
    actor.unknown_86c[1] = 0;
    ReimuObject& entry = Hold(actor, 999, 0);
    entry.duration = 1;
    entry.Update();
    assert(actor.position.x == 100 && entry.sequence == 1 && !entry.sequence_time);
    assert(entry.speed.x == 15 && entry.speed.y == 15 && entry.gravity.y == 0.2f);
    ReimuObject& falling = Hold(actor, 999, 4, 3, -10);
    falling.position.y = 10;
    falling.Update();
    assert(actor.unknown_86c[0] == 1 && falling.sequence == 5 && !falling.position.y);
    assert(!falling.speed.x && !falling.speed.y);
    falling.SetSequence(6);
    falling.direction = -1;
    actor.unknown_86c[1] = 1;
    falling.Update();
    assert(falling.sequence == 7 && falling.direction == 1);
}

void TestOrnamentAndGuard(Fixture& test) {
    Reimu& actor = test.actor;
    actor.action = 780;
    actor.sequence = 0;
    actor.channels.alpha = 127;
    ReimuObject& ornament = Hold(actor, 951, 0);
    ornament.Update();
    assert(ornament.channels.alpha == 127 && ornament.position.x == 400);
    assert(actor.entrance_effect_spawned == 1 && ornament.rotation.z == -35);
    actor.action = 200;
    ornament.Update();
    assert(!ornament.lifetime && !actor.entrance_effect_spawned);
    actor.action = 150;
    actor.guard_effect_active = 1;
    ReimuObject& guard = Hold(actor, 998, 0);
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 154);
    actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160);
    actor.action = 0;
    guard.Update();
    assert(guard.sequence == 1 && !actor.guard_effect_active && guard.channels.alpha == 245);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kReimu, 18);
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestShot);
    Run(TestHomingShot);
    Run(TestNeedles);
    Run(TestRisingRing);
    Run(TestHomingSeal);
    Run(TestSplit);
    Run(TestAttachedSeal);
    Run(TestTrap);
    Run(TestSlidingTrap);
    Run(TestOrb);
    Run(TestKickAndDash);
    Run(TestHeldSpell);
    Run(TestSealFlash);
    Run(TestFantasyMarker);
    Run(TestStorySeal);
    Run(TestStoryDebris);
    Run(TestBarrier);
    Run(TestBarrierRelease);
    Run(TestGather);
    Run(TestEntrance);
    Run(TestOrnamentAndGuard);
    return 0;
}
