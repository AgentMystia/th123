#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/iku.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<IkuObject>::~CHandleManagerEx();
void Iku::Update() { assert(false); }
void Iku::InitializeAction() { assert(false); }
void Iku::HandleInput() { assert(false); }
void Iku::CpuInput() { assert(false); }
void Iku::StoryInput() { assert(false); }
bool Iku::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Iku, IkuObject> Fixture;

// Keep the active frame across ticks unless the test selects a transition.
IkuObject& Hold(Iku& actor, short action, int sequence, float angle = 0, float speed = 4) {
    float args[] = {angle, speed, static_cast<float>(sequence), 0};
    IkuObject& object = CreateAtTestPoint<IkuObject>(actor, action, args);
    object.duration = 1000;
    return object;
}

void TestShot(Fixture& test) {
    IkuObject& shot = Hold(test.actor, 800, 0);
    shot.Update();
    assert(shot.position.x == 96 && shot.position.y == 60 && shot.sequence_time == 1);
    shot.frame_time = 180;
    shot.Update();
    assert(shot.frame_time == 181 && shot.sequence == 0 && shot.position.x == 92);
    shot.Update();
    assert(shot.sequence == 1 && !shot.sequence_time && !shot.frame_time);
    assert(!shot.speed.x && !shot.speed.y && shot.position.x == 92);
    shot.duration = 1;
    shot.Update();
    assert(shot.sequence == 2 && !shot.lifetime);
    IkuObject& lost = Hold(test.actor, 800, 0);
    lost.collision = AttackObject::kClashCanceled;
    lost.Update();
    assert(!lost.lifetime && !lost.sequence_time && lost.position.x == 100);
}

void TestSplit(Fixture& test) {
    test.actor.sounds[2] = 77;
    IkuObject& parent = Hold(test.actor, 801, 0);
    parent.sequence_time = 60;
    parent.Update();
    assert(!parent.lifetime && played_sound == 77 && test.pool.Active().size() == 5);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 4; ++i) {
        CharacterObject* child = *++it;
        assert(child->action == 801 && child->sequence == 1 && child->layer == 1);
        assert(child->parameters[0] == i * 90 + 45 && child->parameters[1] == 15);
        assert(child->position.x == 100 && child->position.y == 60);
    }
    IkuObject& grazing = Hold(test.actor, 801, 0);
    grazing.graze_count = 14;
    grazing.collision = AttackObject::kGrazed;
    grazing.Update();
    assert(grazing.sequence == 2 && !grazing.speed.x && !grazing.speed.y);
    assert(grazing.graze_count == 15 && !grazing.sequence_time);
}

void TestTrail(Fixture& test) {
    IkuObject& spark = Hold(test.actor, 801, 4);
    assert(spark.trail && spark.trail->sampling && spark.action_data[0] == 255);
    spark.Update();
    assert(!spark.channels.alpha && spark.action_data[0] == 250);
    assert(!spark.trail->sampling && spark.trail->decay == 1);
    spark.SetTrailSampling(true, 3);
    assert(spark.trail->sampling && spark.trail->decay == 3);
    spark.action_data[0] = 5;
    spark.Update();
    assert(!spark.lifetime && !spark.action_data[0] && spark.sequence_time == 1);
    IkuObject& plain = Hold(test.actor, 800, 1);
    plain.SetTrailSampling(false, 1);
    assert(!plain.trail);
}

void TestSourceAndHitStop(Fixture& test) {
    Iku& actor = test.actor;
    for (int i = 0; i < 2; ++i) {
        actor.action = i ? 601 : 500;
        actor.hit_stop = 2;
        actor.frame = static_cast<short>(i ? 11 : 12);
        IkuObject& effect = Hold(actor, i ? 851 : 810, 0);
        effect.SetSequence(1);
        effect.Update();
        assert(effect.direction == 1 && effect.position.x == 530 && effect.position.y == 185);
        assert(effect.sequence == 1 && !effect.frame_time);
        ++actor.frame;
        effect.Update();
        assert(effect.sequence == 2 && !effect.sequence_time);
        effect.Update();
        assert(effect.sequence_time == 1);
        actor.action = 0;
        effect.Update();
        assert(!effect.lifetime);
    }
}

void TestArcTiming(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 505;
    actor.sequence = 0;
    actor.frame = 12;
    actor.skill_levels[4] = 3;
    IkuObject& low = Hold(actor, 815, 0);
    low.collision = AttackObject::kHitContact;
    low.action_data[0] = 4;
    low.Update();
    assert(!low.collision && !low.action_data[0] && low.collision_limit == 5);
    assert(low.position.x == 550 && low.position.y == 180);
    actor.frame = 13;
    low.channels.alpha = 20;
    low.Update();
    assert(low.action_data[1] == 1 && !low.collision_limit && !low.channels.alpha);
    assert(low.lifetime && low.sequence_time == 2);
    low.Update();
    assert(!low.lifetime && low.sequence_time == 2);

    actor.action = 506;
    actor.frame = 6;
    actor.sequence = 1;
    IkuObject& high = Hold(actor, 815, 4);
    high.collision = AttackObject::kHitContact;
    high.action_data[0] = 4;
    high.Update();
    assert(high.collision == AttackObject::kHitContact && high.action_data[0] == 5);
    assert(high.position.y == 255 && !high.action_data[1]);
    ++actor.frame;
    high.Update();
    assert(high.action_data[1] == 1 && !high.collision_limit);
}

void TestBeamSteering(Fixture& test) {
    CharacterFrameData& frame = g_CommonCharacterPatterns[822]->next->frames[0];
    frame.x = 7;
    frame.y = 9;
    Iku& actor = test.actor;
    actor.action = 550;
    actor.sequence = 1;
    CharacterFrameData point;
    point.effect_x = 18;
    point.effect_y = 15;
    actor.attack_frame = &point;
    actor.input.vertical = -1;
    IkuObject& parent = Hold(actor, 822, 1, 30, 1);
    IkuObject& child = *parent.linked_children.front();
    child.duration = 1000;
    parent.action_data[1] = 18;
    parent.action_data[2] = 14;
    parent.collision = AttackObject::kBlocked;
    parent.Update();
    assert(parent.position.x == 382 && parent.position.y == 45);
    assert(parent.action_data[1] == -1 && !parent.action_data[2] && !parent.collision);
    assert(parent.extra_box && parent.extra_box->box.x1 == 0 && parent.extra_box->box.x2 == 1680);
    assert(parent.extra_box->box.y1 == -15 && parent.extra_box->box.y2 == 15);
    parent.action_data[1] = -19;
    parent.Update();
    assert(!parent.action_data[1] && parent.parameters[0] == 15);
    assert(parent.rotation.z == 30 && parent.extra_box->angle == 15);
    child.Update();
    assert(child.parameters[0] == 195 && child.rotation.z == 210 && child.extra_box->angle == 195);
    assert(child.position.x == parent.position.x && child.position.y == parent.position.y);
    actor.action = 0;
    parent.Update();
    assert(parent.action_data[0] == 1 && parent.sequence_time == 2);
    parent.scale.y = 0.01f;
    parent.Update();
    assert(!parent.lifetime && !parent.collision_limit && parent.sequence_time == 2);
    actor.attack_frame = 0;
}

void TestGroundSample(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 511;
    g_GroundHeight[100] = 12;
    g_GroundHeight[400] = 46;
    IkuObject& ring = Hold(actor, 820, 0);
    ring.Update();
    assert(ring.position.x == 400 && ring.position.y == 46);
    actor.action = 512;
    actor.position.x = 100;
    ring.Update();
    assert(ring.position.x == 400 && ring.position.y == 46 && ring.sequence_time == 2);
    actor.action = 510;
    ring.Update();
    assert(ring.position.x == 100 && ring.position.y == 12);
}

void TestStrikeMarker(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 300;
    actor.frame = 5;
    IkuObject& effect = Hold(actor, 899, 6);
    effect.Update();
    assert(!effect.action_data[0] && effect.position.x == 100 && effect.position.y == 60);
    assert(effect.channels.alpha == 240 && effect.sequence_time == 1);
    effect.action_data[0] = 1;
    effect.Update();
    assert(effect.action_data[0] == 1 && effect.position.x == 304 && effect.position.y == 189);
    assert(effect.channels.alpha == 240 && effect.sequence_time == 2);
    actor.frame = 6;
    actor.position.y = 140;
    effect.Update();
    assert(effect.action_data[0] == 1 && effect.position.y == 269);
    effect.action_data[0] = 2;
    effect.channels.alpha = 14;
    effect.Update();
    assert(!effect.lifetime && effect.sequence_time == 3 && effect.channels.alpha == 14);
}

void TestGuardAndEntrance(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 154;
    actor.guard_effect_active = 1;
    IkuObject& guard = Hold(actor, 998, 0);
    guard.Update();
    assert(guard.position.x == 342 && guard.position.y == 147 && actor.guard_effect_active);
    actor.action = 150;
    guard.duration = 2;
    guard.Update();
    assert(guard.position.x == 329 && guard.position.y == 197);
    assert(guard.sequence == 1 && !guard.sequence_time && !actor.guard_effect_active);
    actor.action = 158;
    guard.channels.alpha = 10;
    guard.Update();
    assert(guard.position.x == 357 && guard.position.y == 196);
    assert(!guard.channels.alpha && guard.lifetime == 1);

    actor.entrance_tint = 77;
    actor.unknown_86c[0] = 0;
    IkuObject& backdrop = Hold(actor, 995, 0);
    backdrop.Update();
    assert(capture.uv_updates == 1 && capture.uv_x == 0 && capture.uv_y == -15);
    assert(backdrop.channels.green == 77 && backdrop.channels.blue == 77);
    assert(backdrop.channels.alpha == 255);
    actor.unknown_86c[0] = 1;
    backdrop.Update();
    assert(capture.uv_updates == 2 && capture.uv_y == -30 && backdrop.channels.alpha == 250);
    IkuObject& entrance = Hold(actor, 995, 1);
    entrance.position.y = 770;
    entrance.Update();
    assert(entrance.channels.green == 77 && entrance.channels.blue == 77);
    assert(entrance.channels.alpha == 250 && entrance.position.y == 800);
    entrance.Update();
    assert(!entrance.lifetime && entrance.position.y == 830 && entrance.sequence_time == 1);
}

void TestGroundSpray(Fixture& test) {
    Iku& actor = test.actor;
    g_GroundHeight[100] = 14;
    IkuObject& disc = Hold(actor, 802, 0);
    assert(test.pool.Active().size() == 2);
    disc.Update();
    assert(disc.position.x == 96.5f && disc.rotation.z == 38);
    assert(test.pool.Active().size() == 8);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    for (int i = 0; i < 6; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.action == 802 && spark.sequence == 2 && spark.parameters[1] == 20);
        assert(spark.position.x == 100 && spark.position.y == 14);
        assert(spark.parameters[0] >= i * 60 + 30 && spark.parameters[0] <= i * 60 + 60);
        assert(spark.layer == (spark.parameters[0] <= 180 ? 1 : -1));
    }
    disc.sequence_time = 90;
    disc.Update();
    assert(disc.sequence == 1 && !disc.collision_limit && !disc.sequence_time);

    actor.skill_levels[5] = 3;
    IkuObject& arc = Hold(actor, 816, 6);
    arc.sequence_time = 74;
    arc.Update();
    assert(arc.sequence == 6 && arc.sequence_time == 75 && arc.position.x == 96.5f);
    size_t before = test.pool.Active().size();
    arc.Update();
    assert(arc.sequence == 1 && !arc.sequence_time && test.pool.Active().size() == before + 6);
}

void TestArcSource(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 520;
    actor.hit_stop = 2;
    IkuObject& arc = Hold(actor, 811, 2);
    arc.sequence_time = 1;
    arc.Update();
    assert(arc.position.x == 400 && arc.position.y == 60 && arc.sequence_time == 1);
    actor.hit_stop = 0;
    arc.Update();
    assert(arc.sequence_time == 2);
    actor.action = 522;
    arc.Update();
    assert(!arc.lifetime && arc.sequence_time == 2);

    actor.action = 540;
    actor.skill_levels[2] = 0;
    IkuObject& low = Hold(actor, 812, 2);
    low.sequence_time = 20;
    low.channels.alpha = 143;
    low.Update();
    assert(low.position.x == 400 && low.position.y == 60 && low.channels.alpha == 128);
    assert(!low.collision_limit);
    actor.skill_levels[2] = 1;
    IkuObject& upgraded = Hold(actor, 812, 2);
    upgraded.sequence_time = 20;
    upgraded.channels.alpha = 143;
    upgraded.Update();
    assert(upgraded.channels.alpha == 128 && upgraded.collision_limit > 0);
}

void TestDischarge(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 560;
    actor.sequence = 1;
    actor.charging = 1;
    IkuObject& bolt = Hold(actor, 813, 0);
    bolt.sequence_time = 25;
    bolt.speed.x = 5;
    bolt.Update();
    assert(bolt.sequence == 3 && !bolt.sequence_time && !bolt.speed.x && !bolt.speed.y);
    assert(!bolt.collision_limit && !bolt.collision);
    actor.skill_levels[3] = 4;
    bolt.duration = 1000;
    const size_t before = test.pool.Active().size();
    bolt.Update();
    assert(bolt.sequence_time == 11 && bolt.collision_limit == 1);
    assert(test.pool.Active().size() == before + 3);

    IkuObject& repeat = Hold(actor, 856, 3);
    actor.sounds[13] = 53;
    repeat.sequence_time = 5;
    repeat.Update();
    assert(repeat.sequence == 3 && repeat.sequence_time == 6 && played_sound == 53);
    assert(repeat.collision_limit == 1 && !repeat.speed.x && !repeat.speed.y);
    repeat.sequence_time = 30;
    repeat.cancel_count = 2;
    repeat.Update();
    assert(!repeat.sequence_time && repeat.sequence == 3 && repeat.action_data[0] == 1);
    assert(!repeat.collision_limit && !repeat.cancel_count);
}

void TestBoltImpact(Fixture& test) {
    Iku& actor = test.actor;
    actor.skill_levels[6] = 4;
    IkuObject& bolt = Hold(actor, 817, 6);
    bolt.sequence_time = 45;
    size_t before = test.pool.Active().size();
    bolt.Update();
    assert(!bolt.lifetime && bolt.sequence_time == 45 && test.pool.Active().size() == before + 11);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    assert((*++it)->sequence == 1);
    assert((*++it)->sequence == 3);
    assert((*++it)->sequence == 7);
    for (int i = 0; i < 8; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.sequence == 4 && spark.parameters[0] == 22.5f + 45 * i);
        assert(spark.parameters[1] == 30 && spark.layer == (i < 4 ? 1 : -1));
    }
    actor.skill_levels[7] = 4;
    IkuObject& bounce = Hold(actor, 818, 0, 6, -2);
    bounce.position.y = 0;
    bounce.sequence_time = 13;
    bounce.Update();
    assert(bounce.speed.x == 3 && bounce.speed.y == 2);
    assert(bounce.position.x == 97 && bounce.position.y == 2);
}

void TestPairedBeam(Fixture& test) {
    Iku& actor = test.actor;
    actor.skill_levels[11] = 4;
    IkuObject& beam = Hold(actor, 823, 2);
    assert(beam.collision_limit == 4 && beam.linked_children.size() == 2);
    beam.scale.x = 5;
    beam.Update();
    assert(beam.scale.x == 5 && beam.position.x == 96 && beam.extra_box);
    assert(beam.extra_box->box.x1 == -250 && beam.extra_box->box.x2 == 250);

    IkuObject& first = *beam.linked_children.front();
    IkuObject& second = *beam.linked_children.back();
    first.duration = second.duration = 1000;
    first.Update();
    second.Update();
    assert(first.position.x == -154 && second.position.x == 346);
    assert(first.position.y == 60 && second.position.y == 60);
    assert(first.linked_children.size() == 1 && second.linked_children.size() == 1);
    IkuObject& halo = *first.linked_children.front();
    halo.duration = 1000;
    halo.sequence_time = 15;
    halo.Update();
    assert(halo.channels.alpha == 245 && halo.position.x == first.position.x);

    beam.collision = AttackObject::kBlocked;
    beam.action_data[0] = 10;
    beam.Update();
    assert(beam.action_data[0] == 11 && beam.sequence_time == 1 && beam.position.x == 96);
    beam.action_data[0] = 19;
    beam.Update();
    assert(!beam.action_data[0] && !beam.collision && beam.position.x == 92);
    beam.sequence_time = 360;
    beam.Update();
    assert(!beam.collision_limit && beam.position.x == 92 && beam.scale.y == 0.9f);
}

void TestRingBurst(Fixture& test) {
    Iku& actor = test.actor;
    actor.sounds[51] = 52;
    IkuObject& source = Hold(actor, 850, 0, 0, 1);
    source.Update();
    assert(!source.lifetime && played_sound == 52 && test.pool.Active().size() == 10);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 8; ++i) {
        CharacterObject& ring = **++it;
        assert(ring.action == 850 && ring.sequence == 1 && ring.parameters[0] == i * 45);
    }
    IkuObject& flash = static_cast<IkuObject&>(*test.pool.Active().back());
    assert(flash.sequence == 4 && flash.action_values[0] == 1);
    flash.duration = 1000;
    flash.Update();
    assert(flash.scale.x == 2 && flash.scale.y == 2 && flash.action_values[0] == 0.9f);

    IkuObject& ring = static_cast<IkuObject&>(**it);
    ring.duration = 1000;
    ring.Update();
    assert(ring.parameters[0] == 319 && ring.parameters[1] == 0);
    assert(ring.position.x == 100 && ring.position.y == 60);
    ring.collision_limit = 0;
    ring.Update();
    assert(ring.sequence == 2 && ring.sequence_time == 1 && test.pool.Active().size() == 16);
    ++it;
    for (int j = 0; j < 6; ++j) {
        CharacterObject& spark = **++it;
        assert(spark.action == 850 && spark.sequence == 3);
        assert(spark.parameters[0] >= 0 && spark.parameters[0] <= 360);
        assert(spark.parameters[1] >= 6 && spark.parameters[1] <= 12);
    }
}

void TestColumn(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 602;
    IkuObject& strike = Hold(actor, 852, 1);
    strike.Update();
    assert(strike.position.x == 400 && strike.position.y == 1260);
    strike.action_values[0] = 90;
    strike.sequence_time = 25;
    strike.Update();
    assert(strike.position.y == 380 && strike.channels.alpha == 240 && strike.scale.x == 0.95f);
    IkuObject& center = Hold(actor, 852, 2);
    center.collision = AttackObject::kBlocked;
    center.action_data[0] = 4;
    center.collision_limit = 0;
    center.Update();
    assert(!center.collision && !center.action_data[0] && center.collision_limit == 1);
    assert(center.position.x == 400 && center.position.y == 60);
    actor.sequence = 2;
    center.channels.alpha = 15;
    center.Update();
    assert(!center.channels.alpha && center.lifetime == 1 && center.channels.green == 240);
    center.Update();
    assert(!center.lifetime && center.sequence_time == 2);

    // The outer glow expires one tick earlier at the same alpha.
    IkuObject& glow = Hold(actor, 852, 6);
    glow.channels.alpha = 30;
    glow.Update();
    assert(glow.channels.alpha == 15 && glow.channels.red == 240 && glow.channels.green == 240);
    glow.Update();
    assert(!glow.lifetime && glow.channels.alpha == 15 && glow.sequence_time == 1);
}

void TestStorm(Fixture& test) {
    IkuObject& core = Hold(test.actor, 853, 0);
    for (int i = 0; i < 3; ++i) {
        core.Update();
        assert(core.scale.x == (i + 1) * 0.25f && core.linked_children.empty());
    }
    core.Update();
    assert(core.scale.x == 1 && core.action_data[0] == 1 && core.speed.y == 0.1f);
    assert(core.linked_children.size() == 1 && test.pool.Active().size() == 11);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int j = 0; j < 8; ++j) {
        CharacterObject& spark = **++it;
        assert(spark.sequence == 4 && spark.parameters[0] == 22.5f + j * 45);
        assert(spark.layer == (j < 4 ? 1 : -1));
    }
    IkuObject& field = *core.linked_children.front();
    field.duration = 1000;
    field.action_data[1] = 4;
    field.collision = AttackObject::kBlocked;
    field.Update();
    assert(field.position.y == core.position.y && !field.collision && !field.action_data[1]);
    assert(field.extra_box && field.extra_box->box.x1 == -80 && field.extra_box->box.x2 == 80);
    assert(test.pool.Active().size() == 12 && test.pool.Active().back()->sequence == 3);

    // Exhausting the field first signals the core, then starts its own fade.
    field.collision_limit = 0;
    field.Update();
    assert(core.action_data[0] == 2 && field.channels.alpha == 255);
    field.Update();
    assert(field.action_data[0] == 1 && field.channels.alpha == 240);
    core.Update();
    assert(core.channels.alpha == 240 && core.scale.x == 0.9f);
}

void TestRetarget(Fixture& test) {
    Iku& actor = test.actor;
    actor.sounds[13] = 72;
    IkuObject& bolt = Hold(actor, 856, 0);
    bolt.sequence_time = 30;
    bolt.Update();
    assert(bolt.sequence == 3 && !bolt.sequence_time && !bolt.collision_limit);
    assert(!bolt.speed.x && !bolt.speed.y && !bolt.cancel_count);
    bolt.duration = 1000;
    bolt.sequence_time = 5;
    bolt.Update();
    assert(bolt.sequence_time == 6 && bolt.collision_limit == 1 && played_sound == 72);
    assert(test.pool.Active().back()->sequence == 1 && bolt.parameters[0] < -90);
    bolt.Update();
    assert(bolt.position.x > 100 && bolt.position.y > 60);
    bolt.sequence_time = 30;
    bolt.Update();
    assert(!bolt.sequence_time && bolt.action_data[0] == 1 && !bolt.collision_limit);
    bolt.duration = 1000;
    bolt.sequence_time = 30;
    bolt.Update();
    assert(!bolt.sequence_time && bolt.action_data[0] == 2);
    bolt.duration = 1000;
    bolt.sequence_time = 30;
    bolt.Update();
    assert(bolt.sequence_time == 31 && bolt.action_data[0] == 2);
    bolt.sequence_time = 180;
    bolt.Update();
    assert(!bolt.lifetime && bolt.sequence_time == 180);
}

void TestEvasion(Fixture& test) {
    Iku& actor = test.actor;
    actor.evasion_time = 10;
    g_GroundHeight[400] = 60;
    IkuObject& aura = Hold(actor, 857, 0);
    aura.channels.alpha = 240;
    aura.Update();
    assert(aura.position.x == 400 && aura.position.y == 60 && aura.channels.alpha == 250);
    assert(test.pool.Active().size() == 8 && test.pool.Active().back()->action == 815);
    aura.Update();
    assert(aura.channels.alpha == 255);
    actor.position.y += 1;
    aura.Update();
    assert(aura.channels.alpha == 245);
    actor.evasion_time = 0;
    aura.channels.alpha = 10;
    aura.Update();
    assert(aura.action_data[0] == 1 && !aura.lifetime && aura.sequence_time == 3);

    IkuObject& ring = Hold(actor, 858, 0, 0, 1);
    ring.Update();
    assert(ring.scale.x == 2 && ring.scale.y == 2 && ring.parameters[1] == 0.96f);
    IkuObject& flash = Hold(actor, 858, 1);
    float angle = flash.rotation.z;
    flash.Update();
    assert(flash.position.x == 400 && flash.position.y == 161 && flash.channels.alpha == 240);
    assert(flash.rotation.z == angle + 15);
}

void TestVeil(Fixture& test) {
    Iku& actor = test.actor;
    actor.sounds[0] = 33;
    actor.action = 609;
    actor.sequence = 1;
    g_GroundHeight[400] = 50;
    IkuObject& veil = Hold(actor, 859, 2);
    assert(veil.linked_children.size() == 4);
    veil.sequence_time = 1;
    veil.action_data[1] = 14;
    veil.collision = AttackObject::kGrazed;
    veil.Update();
    assert(veil.position.x == 400 && veil.position.y == 160 && veil.sequence_time == 1);
    assert(!veil.collision_limit && !veil.collision && veil.action_data[0] == 1);
    IkuObject& shadow = *veil.linked_children.front();
    shadow.duration = 1000;
    shadow.Update();
    assert(shadow.sequence == 3 && shadow.position.y == 50 && shadow.channels.alpha == 245);
    veil.action_data[3] = 39;
    veil.Update();
    assert(!veil.action_data[0] && !veil.action_data[3] && veil.collision_limit == 1);
    assert(veil.linked_children.size() == 7 && played_sound == 33);
    veil.collision = AttackObject::kBlocked;
    veil.Update();
    assert(veil.action_data[0] == 1 && !veil.collision_limit);
    veil.action_data[2] = 299;
    veil.Update();
    assert(veil.action_data[0] == 2 && veil.channels.alpha == 245);
    shadow.Update();
    assert(shadow.action_data[0] == 2 && shadow.channels.alpha == 245);
    shadow.Update();
    assert(shadow.channels.alpha == 235);
}

void TestSpiral(Fixture& test) {
    Iku& actor = test.actor;
    IkuObject& spiral = Hold(actor, 860, 0);
    spiral.Update();
    spiral.Update();
    // Unlike a straight shot, the spiral adds world-space velocity.
    assert(spiral.position.x == 108 && spiral.position.y == 60);
    spiral.Update();
    assert(spiral.speed.x == 1.5f && spiral.speed.y == 7);
    assert(spiral.position.x == 109.5f && spiral.position.y == 67);
    spiral.sequence_time = 8;
    spiral.Update();
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 2);
    spiral.sequence_time = 450;
    float x = spiral.position.x;
    spiral.Update();
    assert(spiral.action_data[0] == 1 && spiral.position.x == x && spiral.sequence_time == 450);
    spiral.Update();
    assert(spiral.channels.alpha == 245 && spiral.sequence_time == 451);

    actor.action = 660;
    IkuObject& center = Hold(actor, 860, 4);
    center.Update();
    assert(center.position.x == 400 && center.position.y == 335 && center.scale.x == 0.1f);
    actor.sequence = 2;
    center.Update();
    assert(center.action_data[0] == 2 && center.channels.alpha == 240);
}

void TestStar(Fixture& test) {
    IkuObject& star = Hold(test.actor, 861, 4);
    assert(star.linked_children.size() == 5 && test.pool.Active().size() == 11);
    IkuObject& point = *star.linked_children.front();
    IkuObject& edge = *point.linked_children.front();
    point.duration = edge.duration = 1000;
    point.Update();
    assert(point.position.x == 100 && point.position.y == 60);
    assert(point.parameters[0] == -88 && point.parameters[1] == 8);
    assert(point.linked_children.size() == 2 && test.pool.Active().size() == 13);
    edge.Update();
    assert(edge.extra_box && edge.extra_box->angle == 74 && edge.extra_box->box.x2 == 15);
    assert(edge.position.x == point.position.x && edge.position.y == point.position.y);
    point.action_values[0] = 2;
    point.Update();
    assert(point.action_values[0] == 2 && point.parameters[1] == 10);
    star.sequence_time = 240;
    star.Update();
    assert(star.action_data[0] == 1 && star.lifetime);
    point.Update();
    assert(point.action_data[0] == 1 && !point.collision_limit && point.sequence_time == 2);
    edge.Update();
    assert(edge.action_data[0] == 1 && !edge.collision_limit && edge.sequence_time == 1);
    star.Update();
    assert(!star.lifetime);
}

void TestStoryPair(Fixture& test) {
    const float growth[] = {0.025f, 0.04f, 0.06f, 0.05f};
    const float width[] = {2.5f, 4, 6, 7};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        IkuObject& pair = Hold(test.actor, 900, 2, 5, 0);
        pair.Update();
        assert(pair.scale.x == growth[level] && pair.rotation.z == 10);
        assert(pair.position.x == 97 && pair.position.y == 60);
        pair.scale.x = 7;
        pair.sequence_time = 300;
        pair.Update();
        assert(pair.scale.x == width[level] && pair.scale.y == 0.9f && !pair.collision_limit);
        assert(pair.extra_box && pair.extra_box->angle == 15);
    }
}

void TestStrikePatterns(Fixture& test) {
    static const int counts[][4] = {{2, 3, 4, 5}, {4, 6, 8, 10}, {3, 4, 6, 8}};
    static const int intervals[][4] = {{45, 30, 30, 30}, {25, 20, 15, 13}, {40, 40, 40, 40}};
    g_GroundHeight[400] = 40;
    g_GroundHeight[100] = 10;
    for (int pattern = 0; pattern < 3; ++pattern) {
        for (int level = 0; level < 4; ++level) {
            g_Difficulty = level;
            IkuObject& storm = Hold(test.actor, 910, 0, 0, static_cast<float>(pattern));
            size_t before = test.pool.Active().size();
            int interval = intervals[pattern][level];
            int count = counts[pattern][level];
            storm.sequence_time = interval - 1;
            storm.action_data[0] = count - 1;
            storm.Update();
            assert(test.pool.Active().size() == before && storm.sequence_time == interval);
            storm.Update();
            assert(storm.action_data[0] == count && test.pool.Active().size() == before + 2);
            IkuObject& mark = static_cast<IkuObject&>(*test.pool.Active().back());
            assert(mark.sequence == 6 && mark.linked_parent && mark.position.y == 0);
            CharacterObject& strike = *mark.linked_parent;
            assert(strike.action == 910 && strike.sequence == 4);
            assert(strike.direction == 1 || strike.direction == -1);
            if (pattern == 0) {
                assert(strike.position.x == 400 && strike.position.y == 40);
            } else if (pattern == 1) {
                assert(strike.position.x >= -200 && strike.position.x <= 400);
                assert(strike.position.y == 10);
            } else {
                assert(strike.position.x >= 0 && strike.position.x <= 1280);
                assert(strike.position.y == 0);
            }
            assert(strike.parameters[1] == (pattern == 1 ? 15 : 45));
            storm.sequence_time = interval * 2;
            storm.Update();
            assert(!storm.lifetime && test.pool.Active().size() == before + 2);
        }
    }
}

void TestStoryVeil(Fixture& test) {
    const int duration[] = {360, 480, 540, 600};
    Iku& actor = test.actor;
    actor.action = 730;
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        IkuObject& veil = Hold(actor, 920, 2);
        veil.sequence_time = duration[level] - 24;
        veil.collision = AttackObject::kClashLost;
        veil.Update();
        assert(!veil.action_data[0] && !veil.collision && veil.action_data[1] == 2);
        veil.collision = AttackObject::kGrazed;
        veil.Update();
        assert(!veil.action_data[0] && !veil.collision && veil.action_data[1] == 3);
        veil.collision = AttackObject::kClashWon;
        veil.Update();
        assert(veil.action_data[0] == 1 && veil.action_data[1] == 23 && veil.collision_limit);
        veil.Update();
        assert(!veil.collision_limit && veil.channels.alpha == 245);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = 4;
    IkuObject& veil = Hold(actor, 920, 2);
    veil.sequence_time = 360;
    veil.Update();
    assert(veil.action_data[0] == 1);
    for (int pattern = 0; pattern < 3; ++pattern) {
        IkuObject& storm = Hold(actor, 910, 0, 0, static_cast<float>(pattern));
        size_t before = test.pool.Active().size();
        storm.Update();
        assert(storm.sequence_time == 1 && storm.lifetime && test.pool.Active().size() == before);
    }
#endif
}

void TestStoryBeam(Fixture& test) {
    test.actor.sounds[1] = 50;
    IkuObject& beam = Hold(test.actor, 930, 2);
    beam.sequence_time = 59;
    beam.scale.y = 0.25f;
    beam.Update();
    assert(beam.sequence == 2 && beam.scale.y == 0.25f);
    beam.Update();
    assert(beam.sequence == 3 && !beam.sequence_time && beam.collision_limit == 1);
    assert(beam.scale.y == 2 && played_sound == 50);
    beam.duration = 1000;
    beam.sequence_time = 30;
    beam.Update();
    assert(beam.action_data[0] == 1 && beam.collision_limit == 1);
    beam.Update();
    assert(!beam.collision_limit && beam.channels.alpha == 245);
}

void TestSkillRing(Fixture& test) {
    Iku& actor = test.actor;
    actor.action = 531;
    actor.sequence = 2;
    CharacterFrameData point;
    point.effect_x = 65;
    point.effect_y = -40;
    actor.attack_frame = &point;
    IkuObject& anchor = Hold(actor, 821, 3);
    anchor.Update();
    assert(anchor.position.x == 335 && anchor.position.y == 25);
    actor.sequence = 1;
    anchor.Update();
    assert(!anchor.lifetime && anchor.sequence_time == 1);
    actor.attack_frame = 0;
    IkuObject& glow = Hold(actor, 821, 4);
    glow.channels.alpha = 20;
    glow.Update();
    assert(glow.position.x == 400 && glow.position.y == 160);
    assert(!glow.channels.alpha && glow.channels.red == 235 && glow.lifetime);
    glow.Update();
    assert(!glow.lifetime && glow.sequence_time == 1);
    IkuObject& spark = Hold(actor, 821, 5);
    spark.sequence_time = 6;
    spark.Update();
    assert(!spark.lifetime && spark.sequence_time == 6);
}

void TestStrikeFlash(Fixture& test) {
    IkuObject& flash = Hold(test.actor, 898, 1);
    flash.sequence_time = 2;
    flash.Update();
    assert(flash.position.x == 400 && flash.position.y == 160 && flash.scale.x == 0.95f);
    flash.sequence_time = 30;
    flash.Update();
    assert(flash.channels.alpha == 255 && flash.channels.red == 255);
    flash.Update();
    assert(flash.channels.alpha == 250 && flash.channels.red == 240 && flash.channels.green == 240);
    flash.channels.alpha = 5;
    flash.channels.red = 14;
    flash.Update();
    assert(!flash.channels.alpha && flash.channels.red == 14 && flash.channels.green == 240);
    flash.Update();
    assert(!flash.lifetime && flash.sequence_time == 33);
    IkuObject& halo = Hold(test.actor, 898, 2);
    halo.sequence_time = 11;
    halo.Update();
    assert(halo.channels.alpha == 250 && halo.channels.red == 250 && halo.scale.y == 1.01f);
}

void TestParticles(Fixture& test) {
    IkuObject& emitter = Hold(test.actor, 980, 0, 0, 2);
    emitter.Update();
    assert(emitter.sequence_time == 1 && test.pool.Active().size() == 2);
    CharacterObject& particle = *test.pool.Active().back();
    assert(particle.sequence == 1 && !particle.channels.alpha);
    particle.Update();
    assert(particle.channels.alpha == 5 && particle.position.y > 61);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3 && test.pool.Active().size() == 2);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kIku, 13);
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
    Run(TestSplit);
    Run(TestTrail);
    Run(TestSourceAndHitStop);
    Run(TestArcTiming);
    Run(TestBeamSteering);
    Run(TestGroundSample);
    Run(TestStrikeMarker);
    Run(TestGuardAndEntrance);
    Run(TestGroundSpray);
    Run(TestArcSource);
    Run(TestDischarge);
    Run(TestBoltImpact);
    Run(TestPairedBeam);
    Run(TestRingBurst);
    Run(TestColumn);
    Run(TestStorm);
    Run(TestRetarget);
    Run(TestEvasion);
    Run(TestVeil);
    Run(TestSpiral);
    Run(TestStar);
    Run(TestStoryPair);
    Run(TestStrikePatterns);
    Run(TestStoryVeil);
    Run(TestStoryBeam);
    Run(TestSkillRing);
    Run(TestStrikeFlash);
    Run(TestParticles);
    return 0;
}
