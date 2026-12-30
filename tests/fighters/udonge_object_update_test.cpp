#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "core/math.h"
#include "input/progress.h"
#include "fighters/udonge.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<UdongeObject>::~CHandleManagerEx();
void Udonge::Update() { assert(false); }
void Udonge::InitializeAction() { assert(false); }
void Udonge::HandleInput() { assert(false); }
void Udonge::CpuInput() { assert(false); }
void Udonge::StoryInput() { assert(false); }
bool Udonge::HandleCustomEvent(int) { assert(false); return false; }

GameProgress* GetGameProgress() { assert(false); return 0; }
void GameProgress::RecordStoryCard(int, int, int) { assert(false); }
void GameProgress::CompleteStoryCard(int, int, int, int) { assert(false); }
void Character::RemoveTopCard() { assert(false); }

namespace {

typedef ObjectFixture<Udonge, UdongeObject> Fixture;

// Keep the active frame across ticks unless the test selects a transition.
UdongeObject& Hold(Udonge& actor, short action, int sequence, float angle = 0, float speed = 4) {
    float args[] = {angle, speed, static_cast<float>(sequence), 0};
    UdongeObject& object = CreateAtTestPoint<UdongeObject>(actor, action, args);
    object.duration = 1000;
    return object;
}

void TestTail(Fixture& test) {
    UdongeObject& shot = Hold(test.actor, 800, 0);
    assert(shot.trail && test.pool.Active().size() == 2);
    UdongeObject& tail = *static_cast<UdongeObject*>(test.pool.Active().back());
    assert(tail.linked_parent == &shot && tail.sequence == 3);
    shot.Update();
    assert(shot.position.x == 96.5f && shot.position.y == 60 && shot.sequence_time == 1);
    shot.channels.alpha = 175;
    tail.duration = 1000;
    tail.Update();
    assert(tail.position.x == 93 && tail.position.y == 60 && tail.channels.alpha == 175);
    shot.collision = AttackObject::kClashCanceled;
    shot.Update();
    assert(!shot.lifetime && shot.sequence_time == 1);
}

void TestBlast(Fixture& test) {
    UdongeObject& burst = Hold(test.actor, 810, 1);
    burst.scale.x = burst.scale.y = 0.9f;
    burst.Update();
    assert(burst.collision_limit == 4 && burst.action_data[1] == 1);
    assert(burst.scale.x == 1 && burst.scale.y == 1);
    burst.collision = AttackObject::kClashLost;
    burst.Update();
    assert(!burst.collision_limit && burst.frame == 1);
    assert(fabsf(burst.scale.x - 1) < 0.001f);
}

void TestColumn(Fixture& test) {
    test.actor.action = 520;
    UdongeObject& beam = Hold(test.actor, 815, 0, 15, 2);
    assert(test.pool.Active().size() == 2);
    beam.Update();
    assert(beam.position.x == 340 && beam.position.y == 168 && beam.rotation.z == 17);
    test.actor.action = 521;
    beam.Update();
    assert(beam.position.x == 380 && beam.position.y == 205);
    test.actor.action = 0;
    beam.Update();
    assert(beam.sequence == 2 && !beam.sequence_time);
    UdongeObject& light = *static_cast<UdongeObject*>(test.pool.Active().back());
    light.Update();
    assert(!light.lifetime);
}

void TestCone(Fixture& test) {
    test.actor.action = 527;
    test.actor.cone_angle = 12;
    UdongeObject& cone = Hold(test.actor, 816, 0);
    cone.collision = AttackObject::kBlocked;
    cone.Update();
    assert(!cone.collision && cone.collision_limit == 1);
    assert(cone.position.x == 350 && cone.position.y == 200);
    assert(cone.rotation.z == -12 && cone.scale.y == 0.6f);
    cone.parameters[1] = 0;
    test.actor.action = 525;
    cone.Update();
    assert(cone.position.y == 170 && cone.rotation.z == 12);
}

void TestPrism(Fixture& test) {
    test.actor.skill_levels[9] = 4;
    UdongeObject& beam = Hold(test.actor, 817, 0, 30, 5);
    beam.Update();
    assert(beam.extra_box && beam.extra_box->angle == 30);
    assert(test.pool.Active().size() == 2);
    CharacterObject& piece = *test.pool.Active().back();
    assert(piece.sequence == 3 && piece.parameters[3] == beam.scale.x);
    assert(beam.rotation.z == 6 && beam.sequence_time == 1);
}

void TestField(Fixture& test) {
    UdongeObject& field = Hold(test.actor, 820, 1, 2, 20);
    field.scale.x = 1;
    field.sequence_time = 1;
    test.actor.position.x = 100;
    test.actor.position.y = 60;
    test.actor.fade_time = 0;
    field.Update();
    assert(!test.actor.fade_time);
    test.actor.position.y = 59;
    field.Update();
    assert(test.actor.fade_time == 3 && field.channels.alpha == 235);
    field.sequence_time = 20;
    field.Update();
    assert(field.sequence == 2 && !field.sequence_time);
}

void TestClone(Fixture& test) {
    test.actor.action = 560;
    UdongeObject& fixed = Hold(test.actor, 825, 0);
    UdongeObject& homing = Hold(test.actor, 825, 4);
    fixed.Update();
    homing.Update();
    assert(fixed.action_data[0] == 1 && homing.action_data[0] == 1);
    assert(fixed.channels.alpha == 245 && homing.channels.alpha == 245);
    assert(!fixed.sequence_time && homing.sequence_time == 1);
}

void TestClamp(Fixture& test) {
    test.actor.action = 570;
    test.actor.sequence = 1;
    test.actor.action_values[0] = 600;
    UdongeObject& image = Hold(test.actor, 827, 1);
    image.Update();
    assert(image.position.x == 41 && image.position.y == 60 && image.sequence_time == 1);
    test.actor.sequence = 2;
    image.Update();
    assert(image.action_data[0] == 1 && image.channels.alpha == 255 && image.sequence_time == 2);
    image.Update();
    assert(image.channels.alpha == 235 && image.sequence_time == 3);
}

void TestOverlay(Fixture& test) {
    test.actor.action = 301;
    test.actor.hit_stop = 1;
    UdongeObject& flash = Hold(test.actor, 849, 2);
    flash.Update();
    assert(flash.channels.alpha == 243 && !flash.sequence_time);
    test.actor.hit_stop = 0;
    flash.Update();
    assert(flash.channels.alpha == 231 && flash.sequence_time == 1);
}

void TestPoison(Fixture& test) {
    UdongeObject& cloud = Hold(test.actor, 858, 3);
    test.actor.hp = 5;
    test.actor.position.y = 200;
    cloud.Update();
    assert(test.actor.hp == 3 && cloud.channels.alpha == 5);
    test.actor.position.y = 201;
    cloud.Update();
    assert(test.actor.hp == 3 && cloud.channels.alpha == 10);
    test.actor.position.y = 0;
    cloud.Update();
    cloud.Update();
    assert(test.actor.hp == 1 && cloud.channels.alpha == 20);
    cloud.sequence_time = 600;
    cloud.Update();
    assert(cloud.action_data[0] == 1 && cloud.channels.alpha == 15);
}

void TestInvisibility(Fixture& test) {
    test.actor.fade_spell_time = 1;
    UdongeObject& field = Hold(test.actor, 861, 1);
    field.sequence_time = 7;
    field.Update();
    assert(field.sequence == 1 && field.channels.alpha == 245);
    test.actor.fade_spell_time = 0;
    field.Update();
    assert(field.sequence == 2 && !field.sequence_time);
}

void TestHiddenShot(Fixture& test) {
    test.actor.image_time = 0;
    UdongeObject& bullet = Hold(test.actor, 910, 4);
    bullet.channels.alpha = 67;
    bullet.Update();
    assert(!bullet.collision_limit && bullet.channels.alpha == 64);
    assert(bullet.position.x == 96);
    test.actor.image_time = 3;
    bullet.Update();
    assert(bullet.collision_limit == 1 && bullet.channels.alpha == 74);
}

void TestStoryField(Fixture& test) {
    UdongeObject& field = Hold(test.actor, 911, 1, 2, 90);
    field.sequence_time = 1;
    field.action_values[1] = 0;
    field.Update();
    assert(field.position.x == 100);
    g_Difficulty = 1;
    field.Update();
    assert(field.position.x == 97);
    test.actor.hp = 0;
    field.Update();
    assert(field.sequence == 2 && !field.sequence_time);
}

void TestLanding(Fixture& test) {
    UdongeObject& clone = Hold(test.actor, 920, 12);
    clone.position.y = 3;
    clone.speed.y = -2;
    clone.Update();
    assert(clone.sequence == 10 && !clone.sequence_time);
    assert(clone.position.y == 0 && clone.speed.y == 0);
}

void TestGuard(Fixture& test) {
    test.actor.guard_effect_active = true;
    test.actor.action = 150;
    UdongeObject& guard = Hold(test.actor, 998, 0, 0, 0);
    guard.Update();
    assert(guard.position.x == 420 && guard.position.y == 190);
    test.actor.action = 0;
    guard.Update();
    assert(!test.actor.guard_effect_active && guard.channels.alpha == 245);

    guard.channels.alpha = 10;
    guard.Update();
    assert(guard.lifetime && !guard.channels.alpha && guard.sequence_time == 3);
    guard.Update();
    assert(!guard.lifetime && guard.sequence_time == 3);
}

void TestDrain(Fixture& test) {
    test.actor.card_gauge = 1000;
    test.actor.timer_524 = 0;
    UdongeObject& flash = Hold(test.actor, 856, 0);
    flash.duration = 1;
    flash.collision = AttackObject::kHitContact;
    flash.Update();
    assert(flash.sequence == 1 && !flash.sequence_time);
    assert(test.pool.Active().size() == 22);
    assert(test.actor.card_gauge == 500 && test.actor.timer_524 == 360);
    UdongeObject& wave = Hold(test.actor, 857, 0);
    wave.duration = 1;
    wave.collision = AttackObject::kArmoredHit;
    test.actor.card_gauge = 1000;
    wave.Update();
    assert(test.pool.Active().size() == 55);
    assert(test.actor.card_gauge == 0 && test.actor.timer_524 == 600);
    assert(test.pool.Active().back()->action == 856 && test.pool.Active().back()->sequence == 7);
}

void TestStoryImmunity(Fixture& test) {
    test.actor.control_mode = Character::kStoryOpponent;
    test.actor.card_gauge = 500;
    test.actor.timer_524 = 10;
    UdongeObject& flash = Hold(test.actor, 856, 0);
    flash.duration = 1;
    flash.collision = AttackObject::kArmoredHit;
    flash.Update();
    assert(test.pool.Active().size() == 22);
    assert(test.actor.card_gauge == 500 && test.actor.timer_524 == 10);
}

void TestBeamTrail(Fixture& test) {
    UdongeObject& beam = Hold(test.actor, 853, 3);
    beam.scale.x = 3.9f;
    beam.Update();
    assert(beam.extra_box && beam.scale.x == 4 && beam.scale.y == 4);
    UdongeObject& trail = *static_cast<UdongeObject*>(test.pool.Active().back());
    assert(trail.sequence == 1 && trail.linked_parent == &beam);
    trail.Update();
    assert(trail.position.x == beam.position.x && trail.scale.x == 4);
    assert(test.pool.Active().size() == 3);
    assert(test.pool.Active().back()->sequence == 2 && test.pool.Active().back()->scale.x == 4);
}

void TestClashLimit(Fixture& test) {
    UdongeObject& light = Hold(test.actor, 855, 0);
    for (int i = 0; i < 3; ++i) {
        light.collision = AttackObject::kClashWon;
        light.Update();
    }
    assert(light.collision_limit == 3 && light.action_data[0] == 2);
    assert(light.collision == AttackObject::kClashWon);
}

void TestImageTime(Fixture& test) {
    test.actor.action = 610;
    test.actor.image_spell_time = 0;
    UdongeObject& wave = Hold(test.actor, 860, 0);
    wave.sequence_time = 1;
    wave.collision = AttackObject::kArmoredHit;
    wave.Update();
    assert(test.actor.image_spell_time == 360 && wave.action_data[1] == 1);
    test.actor.image_spell_time = 359;
    wave.sequence_time = 3;
    wave.Update();
    assert(test.actor.image_spell_time == 359);
    test.actor.action = 0;
    wave.Update();
    assert(!wave.lifetime);
}

void TestStoryMissile(Fixture& test) {
    UdongeObject& shot = Hold(test.actor, 900, 0);
    shot.sequence_time = 1;
    shot.hp = -600;
    shot.Update();
    assert(!shot.lifetime && shot.sequence_time == 1);
    assert(test.pool.Active().size() == 4);
    assert(test.pool.Active().back()->sequence == 7);
}

void TestAcceleratingShot(Fixture& test) {
    UdongeObject& shot = Hold(test.actor, 801, 0);
    shot.Update();
    assert(shot.parameters[1] == 4.75f && shot.position.x == 95.25f);
    assert(shot.position.y == 60 && shot.sequence_time == 1);
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 3);
    shot.Update();
    assert(shot.position.x == 89.75f && test.pool.Active().size() == 2);
}

void TestLineTransition(Fixture& test) {
    for (int sequence = 1; sequence <= 5; sequence += 4) {
        test.actor.action = 412;
        UdongeObject& beam = Hold(test.actor, 802, sequence, -10);
        beam.sequence_time = 14;
        beam.Update();
        assert(beam.position.x == 390 && beam.position.y == 60 && beam.sequence_time == 15);
        beam.Update();
        assert(beam.sequence == sequence + 1 && !beam.sequence_time);
        beam.SetSequence(static_cast<short>(sequence - 1));
        test.actor.action = 0;
        beam.Update();
        assert(beam.sequence == sequence + 1 && !beam.sequence_time);
    }
}

void TestCluster(Fixture& test) {
    test.actor.skill_levels[4] = 3;
    UdongeObject& cluster = Hold(test.actor, 811, 0, 15);
    cluster.sequence_time = 31;
    cluster.Update();
    assert(!cluster.lifetime && cluster.sequence_time == 31 && test.pool.Active().size() == 11);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    assert((*it)->sequence == 2);
    ++it;
    assert((*it)->sequence == 6);
    for (int i = 0; i < 8; ++i) {
        CharacterObject& shot = **++it;
        assert(shot.action == 811 && shot.sequence == 7 && shot.parameters[0] == 15 + i * 45);
        assert(shot.parameters[1] == 22.5f && shot.parameters[3] == 15);
    }
}

void TestMineBurst(Fixture& test) {
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[8] = static_cast<char>(level);
        UdongeObject& mine = Hold(test.actor, 812, 0);
        mine.sequence_time = 45;
        mine.Update();
        const int shots = 4 + 2 * level;
        assert(!mine.lifetime && test.pool.Active().size() == static_cast<size_t>(3 + shots));
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        ++it;
        assert((*it)->sequence == 2);
        ++it;
        assert((*it)->sequence == 6);
        for (int i = 0; i < shots; ++i) {
            CharacterObject& shard = **++it;
            assert(shard.action == 812 && shard.sequence == 1);
            assert(shard.parameters[0] >= i * 360.0f / shots &&
                   shard.parameters[0] < i * 360.0f / shots + 40);
            assert(shard.parameters[1] >= 6 && shard.parameters[1] < 8);
        }
        test.pool.ClearObjects();
    }
    UdongeObject& canceled = Hold(test.actor, 812, 0);
    canceled.sequence_time = 1;
    test.actor.action = 512;
    canceled.Update();
    assert(!canceled.lifetime && canceled.action_data[4] == 1 && test.pool.Active().size() == 3);
    assert(test.pool.Active().back()->sequence == 6);
}

void TestIllusionRadius(Fixture& test) {
    UdongeObject& field = Hold(test.actor, 821, 1, 2, 60);
    field.sequence_time = 1;
    field.scale.x = 1;
    field.channels.alpha = 9;
    test.actor.position.x = 100;
    test.actor.position.y = 59;
    test.actor.image_time = 0;
    field.Update();
    assert(test.actor.image_time == 3 && !field.channels.alpha);
    test.actor.action = 50;
    field.Update();
    assert(field.sequence == 2 && !field.sequence_time);
}

void TestIllusionRay(Fixture& test) {
    UdongeObject& field = Hold(test.actor, 822, 0);
    test.actor.action = 550;
    field.Update();
    assert(field.position.x == 400 && field.position.y == 180 && field.direction == 1);
    assert(test.pool.Active().size() == 3);
    UdongeObject& ray = *static_cast<UdongeObject*>(test.pool.Active().back());
    assert(ray.sequence == 3 && ray.linked_parent == &field);
    field.position.x = 380;
    field.position.y = 140;
    ray.Update();
    assert(ray.position.x == 380 && ray.position.y == 140 && ray.channels.alpha == 245);
    test.actor.sequence = 2;
    field.Update();
    assert(!field.lifetime && field.sequence_time == 1);
}

void TestOrbitRelease(Fixture& test) {
    test.actor.action = 565;
    test.actor.action_data[0] = 19;
    test.actor.action_values[0] = 60;
    UdongeObject& clone = Hold(test.actor, 826, 2);
    clone.Update();
    assert(clone.sequence == 2 && clone.position.x == 340 && clone.position.y == 60);
    test.actor.action_data[0] = 20;
    clone.collision = AttackObject::kHitContact;
    clone.Update();
    assert(clone.sequence == 3 && !clone.collision && clone.collision_limit == 1);
    test.actor.action_values[0] = 0;
    clone.Update();
    assert(!clone.lifetime && clone.position.x == 400);
}

void TestAfterimage(Fixture& test) {
    UdongeObject& model = Hold(test.actor, 848, 3);
    test.actor.attack_frame = model.attack_frame;
    test.actor.image_count = 1;
    UdongeObject& image = Hold(test.actor, 847, 0, 0, 30);
    test.actor.direction = -1;
    test.actor.rotation.z = 38;
    test.actor.center.x = 12;
    image.Update();
    assert(image.position.x == 370 && image.position.y == 60 && image.direction == -1);
    assert(image.rotation.z == 38 && image.center.x == 12 && image.channels.alpha == 10);
    image.action_data[0] = 1;
    test.actor.channels.alpha = 115;
    test.actor.image_count = 0;
    image.Update();
    assert(image.action_data[0] == 2 && image.channels.alpha == 115);
    image.Update();
    assert(image.channels.alpha == 105 && !image.sequence_time);
    test.actor.attack_frame = 0;
}

void TestDimImage(Fixture& test) {
    UdongeObject& image = Hold(test.actor, 848, 3);
    image.channels.alpha = 30;
    image.Update();
    assert(image.channels.alpha == 15 && image.position.x == 88 && !image.sequence_time);
    assert(fabsf(image.position.y - 66.7f) < 0.001f);
    image.Update();
    assert(!image.lifetime && image.position.x == 76 && !image.sequence_time);
}

void TestBeamSpark(Fixture& test) {
    UdongeObject& spark = Hold(test.actor, 850, 2);
    spark.Update();
    assert(spark.scale.x == 0.1f && spark.scale.y == 0.1f);
    assert(spark.position.x == 96 && spark.channels.alpha == 245);
    assert(spark.channels.red == 255 && spark.channels.green == 245 && spark.channels.blue == 245);
}

void TestTimedBurst(Fixture& test) {
    UdongeObject& missile = Hold(test.actor, 852, 0);
    missile.parameters[3] = 3;
    missile.sequence_time = 3;
    missile.Update();
    assert(!missile.lifetime && missile.parameters[1] == 3.8f && missile.sequence_time == 3);
    assert(test.pool.Active().size() == 6);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    assert((*it)->sequence == 1);
    for (int i = 0; i < 4; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.action == 852 && spark.sequence == 2);
        assert(spark.parameters[0] >= 0 && spark.parameters[0] < 360);
        assert(spark.parameters[1] >= 15 && spark.parameters[1] < 20);
    }
}

void TestMirror(Fixture& test) {
    test.actor.action = 604;
    UdongeObject& mirror = Hold(test.actor, 854, 0, 7, 5);
    mirror.collision = AttackObject::kHitContact;
    for (int i = 0; i < 3; ++i) {
        mirror.Update();
        assert(mirror.collision && mirror.action_data[0] == i + 1);
    }
    mirror.Update();
    assert(!mirror.collision && !mirror.action_data[0] && mirror.rotation.z == 27);
    assert(mirror.position.x == 380 && mirror.position.y == 205);
    assert(test.pool.Active().size() == 3);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    UdongeObject& child = *static_cast<UdongeObject*>(*++it);
    assert(child.sequence == 3 && child.linked_parent == &mirror);
    test.actor.sequence = 2;
    mirror.Update();
    assert(mirror.sequence == 2 && !mirror.sequence_time);
    child.Update();
    assert(!child.lifetime && !child.sequence_time);
}

void TestFlareStages(Fixture& test) {
    UdongeObject& flare = Hold(test.actor, 859, 0);
    flare.Update();
    assert(test.pool.Active().size() == 3 && flare.channels.alpha == 225);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    assert((*it)->sequence == 2);
    ++it;
    UdongeObject& ring = *static_cast<UdongeObject*>(*it);
    assert(ring.sequence == 1);
    ring.duration = 1000;
    ring.channels.alpha = 10;
    ring.Update();
    assert(ring.lifetime && !ring.channels.alpha && ring.sequence_time == 1);
    ring.Update();
    assert(!ring.lifetime && ring.sequence_time == 1);
    flare.sequence_time = 15;
    flare.channels.alpha = 25;
    flare.Update();
    assert(!flare.channels.alpha && test.pool.Active().size() == 4);
    CharacterObject& spark = *test.pool.Active().back();
    assert(spark.sequence == 3 && spark.position.x >= 300 && spark.position.x < 500);
    assert(spark.position.y >= 110 && spark.position.y < 310);
    flare.sequence_time = 50;
    flare.Update();
    assert(!flare.lifetime && flare.sequence_time == 50 && test.pool.Active().size() == 5);
}

void TestStoryCone(Fixture& test) {
    test.actor.action = 726;
    test.actor.cone_angle = 32;
    for (int side = 0; side < 2; ++side) {
        UdongeObject& beam = Hold(test.actor, 912, 0, 0, static_cast<float>(side));
        beam.sequence_time = 9;
        beam.Update();
        assert(beam.position.x == 350 && beam.position.y == 170);
        assert(beam.rotation.z == (side ? -32 : 32) && beam.scale.x == 35 && beam.scale.y == 1.1f);
    }
}

void TestParticles(Fixture& test) {
    UdongeObject& emitter = Hold(test.actor, 980, 0, 0, 2);
    emitter.Update();
    assert(test.pool.Active().size() == 2);
    CharacterObject& particle = *test.pool.Active().back();
    assert(particle.sequence == 1 && particle.parameters[0] == emitter.action_values[0]);
    particle.Update();
    assert(particle.channels.alpha == 5 && particle.speed.y == 1.01f);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kUdonge, 20);
    test.actor.action = 0;
    test.actor.sequence = test.actor.frame = 0;
    test.actor.direction = 1;
    test.actor.hp = 1000;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestTail);
    Run(TestBlast);
    Run(TestColumn);
    Run(TestCone);
    Run(TestPrism);
    Run(TestField);
    Run(TestClone);
    Run(TestClamp);
    Run(TestOverlay);
    Run(TestPoison);
    Run(TestInvisibility);
    Run(TestHiddenShot);
    Run(TestStoryField);
    Run(TestLanding);
    Run(TestGuard);
    Run(TestDrain);
    Run(TestStoryImmunity);
    Run(TestBeamTrail);
    Run(TestClashLimit);
    Run(TestImageTime);
    Run(TestStoryMissile);
    Run(TestAcceleratingShot);
    Run(TestLineTransition);
    Run(TestCluster);
    Run(TestMineBurst);
    Run(TestIllusionRadius);
    Run(TestIllusionRay);
    Run(TestOrbitRelease);
    Run(TestAfterimage);
    Run(TestDimImage);
    Run(TestBeamSpark);
    Run(TestTimedBurst);
    Run(TestMirror);
    Run(TestFlareStages);
    Run(TestStoryCone);
    Run(TestParticles);
    return 0;
}
