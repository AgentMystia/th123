#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/suwako.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<SuwakoObject>::~CHandleManagerEx();
void Suwako::Update() {
    assert(false);
}
void Suwako::InitializeAction() {
    assert(false);
}
void Suwako::HandleInput() {
    assert(false);
}
void Suwako::CpuInput() {
    assert(false);
}
void Suwako::StoryInput() {
    assert(false);
}
bool Suwako::HandleCustomEvent(int) {
    assert(false);
    return false;
}

namespace {

typedef ObjectFixture<Suwako, SuwakoObject> Fixture;

// Start through the real action initializer, then hold the synthetic frame
// for the duration of a test unless it needs an animation transition.
SuwakoObject& Hold(Suwako& actor, short action, int sequence, float angle = 0, float speed = 4, float extra = 0,
                   char direction = 1) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    SuwakoObject& object = CreateAtTestPoint<SuwakoObject>(actor, action, args, direction);
    object.duration = 1000;
    return object;
}

void TestDroplet(Fixture& test) {
    SuwakoObject& drop = Hold(test.actor, 800, 0);
    drop.action_values[1] = 0;
    drop.sequence_time = 180;
    drop.Update();
    assert(drop.trail && drop.lifetime && drop.sequence_time == 181);
    assert(drop.parameters[1] == 4.25f && drop.position.x == 104.25f);
    assert(drop.action_values[1] == 8 && !drop.action_values[0]);
    drop.Update();
    assert(!drop.lifetime && drop.sequence_time == 181);
    assert(test.pool.Active().size() == 5);
    CharacterObject& spark = *test.pool.Active().back();
    assert(spark.action == 800 && spark.sequence == 1);
    spark.channels.alpha = 6;
    spark.Update();
    assert(!spark.lifetime && !spark.sequence_time);
}

void TestStone(Fixture& test) {
    SuwakoObject& stone = Hold(test.actor, 801, 0);
    stone.Update();
    assert(stone.rotation.z == 33 && stone.position.x == 104);
    assert(test.pool.Active().size() == 2);
    CharacterObject& ghost = *test.pool.Active().back();
    assert(ghost.sequence == 1 && ghost.rotation.z == 33);
    stone.collision = AttackObject::kBlocked;
    stone.Update();
    assert(stone.collision == AttackObject::kNoContact && stone.position.x == 108);
    stone.collision_limit = 0;
    stone.collision = AttackObject::kHitContact;
    stone.Update();
    assert(stone.sequence == 3 && !stone.sequence_time);
    assert(stone.speed.x == -2 && stone.speed.y == 7.5f);
    stone.Update();
    assert(stone.speed.y == 7 && stone.position.y == 67 && stone.channels.alpha == 245);
}

void TestSurface(Fixture& test) {
    Suwako& actor = test.actor;
    actor.sounds[3] = 77;
    actor.position.x = 180;
    SuwakoObject& wave = Hold(actor, 805, 0, 0, 5, 1);
    wave.sequence_time = 1;
    g_GroundHeight[100] = 17;
    wave.Update();
    assert(wave.position.x == 105 && wave.position.y == 17 && wave.lifetime);
    assert(!played_sound && test.pool.Active().size() == 1);
    wave.Update();
    assert(played_sound == 77 && !wave.lifetime);
    assert(test.pool.Active().size() == 13);
    std::list<CharacterObject*>::const_iterator it = test.pool.Active().begin();
    ++it;
    assert((*it)->action == 805 && (*it)->sequence == 3);
    ++it;
    assert((*it)->action == 811 && (*it)->sequence == 4);
}

void TestOrbitRelease(Fixture& test) {
    Suwako& actor = test.actor;
    CharacterFrameData frame;
    CharacterFrameData* saved = actor.attack_frame;
    actor.attack_frame = &frame;
    actor.action = 412;
    frame.effect_y = -60;
    SuwakoObject& shot = Hold(actor, 806, 0, 0, 50);
    shot.action_values[0] = 0;
    shot.Update();
    assert(shot.position.x == 450 && shot.position.y == 120 && shot.layer == -1);
    assert(shot.parameters[0] == 6 && shot.channels.alpha == 20);
    actor.release_orbiting_shots = true;
    shot.Update();
    assert(shot.action_data[0] == 1 && shot.collision_limit == 1);
    assert(shot.channels.alpha == 255 && shot.parameters[1] >= 15.25f && shot.parameters[1] <= 24.25f);
    const float released = shot.parameters[1];
    shot.Update();
    assert(shot.parameters[1] == released + 0.25f);
    actor.action = 414;
    actor.sequence = 3;
    SuwakoObject& lost = Hold(actor, 806, 1);
    lost.Update();
    assert(lost.action_data[0] == 2 && !lost.collision_limit && !lost.sequence_time);
    actor.attack_frame = saved;
}

void TestSplash(Fixture& test) {
    Suwako& actor = test.actor;
    actor.sounds[9] = 37;
    SuwakoObject& falling = Hold(actor, 807, 0);
    falling.sequence_time = 1;
    falling.position.y = -1;
    falling.Update();
    assert(falling.sequence == 1 && !falling.sequence_time && played_sound == 37);
    assert(!falling.speed.x && !falling.speed.y && test.pool.Active().size() == 2);
    falling.Update();
    assert(falling.channels.alpha == 235 && falling.channels.red == 235);
    SuwakoObject& bubble = Hold(actor, 808, 0);
    bubble.position.y = -1;
    bubble.Update();
    assert(bubble.action_data[0] == 1 && !bubble.sequence_time && !bubble.collision_limit);
    assert(test.pool.Active().size() == 5);
    bubble.Update();
    assert(!bubble.speed.x && !bubble.speed.y && bubble.channels.alpha == 235);
}

void TestCurse(Fixture& test) {
    Suwako& actor = test.actor;
    actor.skill_levels[3] = 3;
    SuwakoObject& orb = Hold(actor, 825, 0);
    orb.action_values[2] = 0.975f;
    orb.sequence_time = 1;
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.collision_limit == 4);
    assert(orb.action_values[2] == 1 && orb.sequence_time == 2);
    orb.collision = AttackObject::kHitContact;
    orb.Update();
    assert(actor.curse_type >= 1 && actor.curse_type <= 3);
    assert(actor.curse_time == 480 && orb.action_data[2]);
    const int type = actor.curse_type;
    --actor.curse_time;
    orb.Update();
    assert(actor.curse_time == 479 && actor.curse_type == type);
    orb.action_data[1] = 4;
    orb.Update();
    assert(orb.collision == AttackObject::kNoContact);
    assert(!orb.action_data[1] && !orb.action_data[2]);
    orb.collision = AttackObject::kArmoredHit;
    orb.Update();
    assert(orb.lifetime && actor.curse_time == 479);

    actor.curse_time = 0;
    SuwakoObject& blocked = Hold(actor, 825, 8);
    blocked.action_data[0] = 1;
    blocked.collision_limit = 4;
    blocked.collision = AttackObject::kBlocked;
    blocked.Update();
    assert(!blocked.lifetime && !blocked.collision_limit && !blocked.sequence_time);
    assert(actor.curse_time == 90);
}

void TestCurseField(Fixture& test) {
    Suwako& actor = test.actor;
    actor.skill_levels[7] = 2;
    actor.position.x = 250;
    actor.position.y = 100;
    actor.movement_scale.x = 1;
    actor.movement_scale.y = 0.75f;
    SuwakoObject& field = Hold(actor, 826, 2, 3, 1);
    field.Update();
    assert(actor.curse_type == 3 && actor.curse_time == 30);
    assert(actor.movement_scale.x == 0.6f && actor.movement_scale.y == 0.75f);
    actor.curse_time = 0;
    actor.movement_scale.x = 1;
    actor.position.x += 1;
    field.Update();
    assert(!actor.curse_time && actor.movement_scale.x == 1);
    actor.position.x -= 1;
    actor.position.y += 1;
    field.sequence_time = 320;
    field.Update();
    assert(!actor.curse_time && field.action_data[0]);
    actor.position.y -= 1;
    field.Update();
    assert(!actor.curse_time && field.lifetime);
}

void TestBonusOrb(Fixture& test) {
    Suwako& actor = test.actor;
    actor.bonus_condition = 1;
    actor.bonus_orbs_active = actor.bonus_orbs_fast = true;
    SuwakoObject& orb = Hold(actor, 827, 5, -95);
    orb.Update();
    assert(orb.parameters[0] == -90 && orb.parameters[1] == 100);
    assert(orb.layer == -1 && orb.position.y == 185);
    assert(orb.scale.x == 0.05f && orb.scale.y == orb.scale.x);
    actor.bonus_orbs_fast = false;
    orb.parameters[0] = 89;
    orb.Update();
    assert(orb.layer == 1 && orb.parameters[0] == 90);
    actor.bonus_condition = 0;
    orb.Update();
    assert(!actor.bonus_orbs_active && orb.action_data[0] == 1);
    orb.channels.alpha = 4;
    orb.Update();
    assert(!orb.lifetime && orb.sequence_time == 3);
}

void TestSpray(Fixture& test) {
    SuwakoObject& shallow = Hold(test.actor, 848, 2);
    test.actor.hit_stop = 1;
    shallow.Update();
    assert(shallow.position.x == 108 && shallow.parameters[1] == 3.5f);
    assert(shallow.channels.alpha == 250 && !shallow.sequence_time);
    test.actor.hit_stop = 0;
    shallow.channels.alpha = 5;
    shallow.Update();
    assert(shallow.position.x == 111.5f && !shallow.lifetime);

    SuwakoObject& wave = Hold(test.actor, 863, 5, 0, 4, 1);
    wave.Update();
    assert(wave.parameters[1] == 2.75f && wave.position.x == 108);
    assert(wave.channels.alpha == 255);
    wave.Update();
    assert(wave.channels.alpha == 245 && wave.position.x == 113.5f);
    wave.channels.alpha = 9;
    wave.Update();
    assert(!wave.lifetime && wave.position.x == 115);
}

void TestClosingWave(Fixture& test) {
    Suwako& actor = test.actor;
    actor.sounds[107] = 82;
    SuwakoObject& left = Hold(actor, 900, 8, 0, 0.5f, 0, -1);
    left.action_data[0] = 1;
    left.action_values[2] = 1;
    left.sequence_time = 9;
    left.Update();
    assert(left.position.x == actor.position.x && !left.position.y);
    assert(left.action_data[0] == 2 && !left.collision_limit && left.sequence_time == 1);
    assert(!played_sound && test.pool.Active().size() == 2);
    assert(test.pool.Active().back()->sequence == 7);
    SuwakoObject& right = Hold(actor, 900, 9, 0, 0.5f);
    right.action_data[0] = 1;
    right.action_values[2] = 1;
    right.Update();
    assert(played_sound == 82 && right.action_data[0] == 2);
    assert(!right.parameters[1] && right.sequence_time == 1);
    // Twelve radial particles, twelve fragments and one extra particle on tick zero.
    assert(test.pool.Active().size() == 28);
    right.position.y = -300;
    right.Update();
    assert(!right.lifetime);
}

void TestOrbitingJets(Fixture& test) {
    Suwako& actor = test.actor;
    // The sign test is inside the call to Sin. An angle of -270 therefore
    // picks the back layer even though the sine of 270 degrees is negative.
    SuwakoObject& low = Hold(actor, 920, 6, -270, 100);
    low.Update();
    assert(low.layer == -1 && low.position.y == 140);
    assert(low.channels.alpha == 15 && low.parameters[0] == -269);
    assert(low.parameters[1] == 100.25f);
    SuwakoObject& high = Hold(actor, 920, 7, 90, 100);
    high.Update();
    assert(high.layer == 1 && high.position.y == 340);
    actor.action = 730;
    actor.sequence = 3;
    low.Update();
    assert(low.action_data[0] == 1 && low.channels.alpha == 255);
    assert(low.parameters[1] >= 2.15f && low.parameters[1] <= 9.15f);
    high.Update();
    assert(!high.action_data[0] && high.channels.alpha == 30);
    high.action_data[0] = 2;
    high.speed.x = high.speed.y = 5;
    high.Update();
    assert(!high.speed.x && !high.speed.y && high.channels.alpha == 22);
}

void TestStoryClock(Fixture& test) {
    Suwako& actor = test.actor;
    SuwakoObject& clock = Hold(actor, 949, 0);
    actor.story_countdown_start = 1;
    actor.story_countdown = 12;
    actor.hp = 0;
    clock.Update();
    assert(actor.story_countdown_start == 1 && actor.story_countdown == 12);
    actor.hp = 1;
    clock.Update();
    assert(actor.story_countdown_start == 60 && actor.story_countdown == 11);
    actor.hp = 0;
    actor.story_countdown_start = 0;
    clock.Update();
    assert(actor.story_countdown_start == 60 && actor.story_countdown == 10);
    assert(!clock.sequence_time);
}

void TestRisingGround(Fixture& test) {
    SuwakoObject& ground = Hold(test.actor, 970, 2);
    ground.sequence_time = 58;
    ground.position.y = 1278;
    ground.action_values[0] = 1;
    ground.Update();
    assert(ground.position.y == 1279 && ground.action_values[0] == 2.5f);
    assert(g_GroundHeight[0] == 1279 && g_GroundHeight[kStageWidth - 1] == 1279);
    ground.Update();
    assert(ground.position.y == 1280 && g_GroundHeight[640] == 1280);
    assert(ground.sequence_time == 60 && ground.lifetime);
    ground.Update();
    for (int i = 0; i < kStageWidth; ++i) {
        assert(g_GroundHeight[i] == 0);
    }
    assert(ground.sequence_time == 60 && !ground.lifetime);
}

void TestScrollingBackground(Fixture& test) {
    SuwakoObject& panel = Hold(test.actor, 970, 7);
    panel.position.y = 0;
    panel.Update();
    assert(panel.position.y == -0.375f && panel.action_data[0] == 1);
    assert(test.pool.Active().size() == 2);
    CharacterObject& next = *test.pool.Active().back();
    assert(next.sequence == 8 && next.position.y == 511 && next.layer == -2);
    panel.Update();
    assert(test.pool.Active().size() == 2);
    panel.position.y = -512;
    panel.Update();
    assert(!panel.lifetime);
    SuwakoObject& last = Hold(test.actor, 970, 10);
    last.position.y = 0.25f;
    last.Update();
    assert(last.position.y == 0 && last.lifetime && !last.action_data[0]);
}

void TestRelay(Fixture& test) {
    Suwako& actor = test.actor;
    actor.action = 309;
    SuwakoObject& shadow = Hold(actor, 989, 10);
    shadow.collision = AttackObject::kHitContact;
    shadow.Update();
    assert(actor.collision == AttackObject::kHitContact && shadow.action_data[0] == 1);
    shadow.collision = AttackObject::kBlocked;
    shadow.Update();
    assert(actor.collision == AttackObject::kHitContact && shadow.collision_limit == 1);
    actor.action = 310;
    shadow.Update();
    assert(!shadow.collision_limit && shadow.lifetime);
}

void TestLeaf(Fixture& test) {
    Suwako& actor = test.actor;
    CharacterFrameData frame;
    CharacterFrameData* saved = actor.attack_frame;
    actor.attack_frame = &frame;
    actor.direction = -1;
    frame.unknown_a0[0] = 2;
    g_GroundHeight[400] = 15;
    SuwakoObject& leaf = Hold(actor, 990, 1);
    leaf.Update();
    assert(leaf.sequence == 2 && !leaf.sequence_time && leaf.shadow && leaf.channels.alpha == 255);
    assert(leaf.direction == -1 && leaf.position.x == 400 && leaf.position.y == 15);
    actor.action = 331;
    leaf.Update();
    assert(!leaf.shadow && !leaf.channels.alpha && leaf.sequence_time == 1);
    actor.action = 3;
    leaf.Update();
    assert(leaf.sequence == 3 && leaf.channels.alpha == 255 && leaf.shadow);
    actor.attack_frame = saved;
}

void TestGuard(Fixture& test) {
    Suwako& actor = test.actor;
    actor.action = 154;
    actor.guard_effect_active = 1;
    SuwakoObject& guard = Hold(actor, 998, 0);
    guard.Update();
    assert(guard.position.x == 440 && guard.position.y == 208 && guard.rotation.z == 15);
    assert(test.pool.Active().size() == 2);
    CharacterObject& flash = *test.pool.Active().back();
    flash.Update();
    assert(flash.sequence == 1 && flash.rotation.z == 25 && flash.channels.alpha == 240);
    actor.action = 158;
    guard.Update();
    assert(guard.position.x == 450 && guard.position.y == 181);
    actor.action = 159;
    guard.Update();
    assert(!actor.guard_effect_active && guard.action_data[0] == 1);
    guard.Update();
    assert(guard.channels.alpha == 245);
}

void TestFlight(Fixture& test) {
    SuwakoObject& flight = Hold(test.actor, 999, 0);
    flight.duration = 1;
    flight.Update();
    assert(test.actor.position.x == 100 && flight.sequence == 1);
    assert(flight.speed.x == 15 && flight.speed.y == 15 && flight.gravity.y == 0.2f);
    flight.Update();
    assert(test.actor.position.x == 100 && flight.position.x == 115 && flight.speed.y == 14.8f);
    flight.position.x = 1481;
    flight.Update();
    assert(test.actor.position.x == 1481 && !flight.lifetime);
}

void TestExpandingLight(Fixture& test) {
    SuwakoObject& light = Hold(test.actor, 857, 0);
    assert(test.pool.Active().size() == 3 && light.scale.x == 0.2f);
    light.scale.x = 1.4f;
    light.action_data[1] = 78;
    light.Update();
    assert(light.action_data[0] == 1 && light.action_data[1] == 79);
    assert(light.scale.x == 1.5f && light.scale.y == 1.5f && light.collision_limit == 1);
    light.Update();
    assert(light.action_data[0] == 2 && light.action_data[1] == 80 && !light.collision_limit);
    assert(light.scale.x == 1.5f * 0.9f && light.parameters[1] == 3.8f);
    light.scale.x = 0.5f;
    light.channels.alpha = 15;
    light.Update();
    assert(light.lifetime && !light.channels.alpha && light.sequence_time == 3);
    light.Update();
    assert(!light.lifetime && light.sequence_time == 3);
}

void TestLightThresholds(Fixture& test) {
    for (int sequence = 1; sequence <= 3; ++sequence) {
        const unsigned char step = sequence == 3 ? 6 : 20;
        SuwakoObject& glow = Hold(test.actor, 857, sequence, 0, 0, 0, -1);
        glow.channels.alpha = step + 1;
        glow.speed.x = 4;
        glow.speed.y = -2;
        glow.Update();
        assert(glow.channels.alpha == 1 && glow.lifetime && glow.sequence_time == 1);
        assert(glow.position.x == 96 && glow.position.y == 58);
        glow.channels.alpha = step;
        glow.Update();
        assert(!glow.lifetime && glow.sequence_time == 1);
        assert(glow.position.x == 96 && glow.position.y == 58);
    }
}

void TestWideStrike(Fixture& test) {
    Suwako& actor = test.actor;
    actor.action = 608;
    actor.sequence = 1;
    actor.action_data[0] = 0;
    SuwakoObject& strike = Hold(actor, 858, 0, 35);
    assert(!strike.channels.alpha && test.pool.Active().size() == 2);
    strike.scale.x = 0.8f;
    strike.Update();
    assert(strike.channels.alpha == 10 && strike.scale.x == 1 && strike.scale.y == 1);
    assert(strike.extra_box && strike.extra_box->angle == 35);
    assert(strike.extra_box->box.x1 == -100 && strike.extra_box->box.x2 == 100);
    strike.channels.alpha = 246;
    strike.collision = AttackObject::kHitContact;
    strike.Update();
    assert(strike.channels.alpha == 255 && strike.action_data[0] == 1 && actor.action_data[0] == 1);
    strike.Update();
    assert(!strike.collision_limit && strike.channels.alpha == 250);
    SuwakoObject& ring = Hold(actor, 858, 2, 0, 3);
    assert(ring.scale.x == 3 && ring.scale.y == 3);
    ring.Update();
    assert(ring.sequence_time == 1 && ring.lifetime);
    actor.sequence = 4;
    ring.Update();
    assert(ring.sequence_time == 1 && !ring.lifetime);
}

void TestFlameMinimums(Fixture& test) {
    SuwakoObject& spark = Hold(test.actor, 859, 5);
    spark.scale.x = 1;
    assert(spark.parameters[1] == 0.25f);
    spark.channels.alpha = 5;
    spark.Update();
    assert(spark.scale.x == 1.25f && spark.scale.y == 1.25f);
    assert(spark.lifetime && !spark.channels.alpha && spark.parameters[1] == 0.2f);
    spark.parameters[1] = 0.01f;
    spark.Update();
    assert(!spark.lifetime && spark.parameters[1] == 0.01f);
    test.actor.action = 609;
    test.actor.sequence = 2;
    test.actor.frame = 1;
    SuwakoObject& flare = Hold(test.actor, 859, 6, 0, 0.03125f);
    flare.Update();
    assert(flare.ignore_time_stop && flare.action_data[0] && !flare.sequence_time);
    assert(flare.scale.x == 0.53125f && flare.scale.y == 0.53125f);
    assert(flare.parameters[1] == 0.025f);
    flare.channels.alpha = 35;
    flare.Update();
    assert(flare.lifetime && !flare.channels.alpha && flare.sequence_time == 1);
    flare.Update();
    assert(!flare.lifetime && flare.sequence_time == 1);
}

void TestFlakeGravity(Fixture& test) {
    SuwakoObject& heavy = Hold(test.actor, 809, 6);
    SuwakoObject& light = Hold(test.actor, 809, 9);
    heavy.position.y = light.position.y = 60;
    heavy.speed.y = light.speed.y = 0;
    heavy.action_values[0] = light.action_values[0] = 8;
    heavy.rotation.z = light.rotation.z = 12;
    heavy.channels.alpha = light.channels.alpha = 10;
    heavy.Update();
    light.Update();
    assert(heavy.position.y == 59.5f && light.position.y == 59.75f);
    assert(heavy.rotation.z == 20 && light.rotation.z == 20);
    assert(!heavy.channels.alpha && !light.channels.alpha);
    heavy.Update();
    assert(!heavy.lifetime && heavy.position.y == 59.5f && heavy.sequence_time == 1);
}

void TestJetSpray(Fixture& test) {
    SuwakoObject& spray = Hold(test.actor, 810, 2);
    spray.channels.alpha = 8;
    spray.channels.red = spray.channels.green = spray.channels.blue = 100;
    spray.speed.y = 0;
    spray.Update();
    assert(spray.lifetime && !spray.channels.alpha && spray.speed.y == -0.3f);
    assert(spray.channels.red == 92 && spray.channels.green == 92 && spray.channels.blue == 100);
    SuwakoObject& foam = Hold(test.actor, 811, 2);
    foam.channels.alpha = 3;
    foam.speed.x = 10;
    foam.position.x = 100;
    foam.Update();
    assert(foam.lifetime && !foam.channels.alpha && foam.sequence_time == 1);
    assert(foam.position.x > 109.79f && foam.position.x < 109.81f);
    SuwakoObject& bubble = Hold(test.actor, 812, 2);
    bubble.channels.alpha = 15;
    bubble.scale.x = 1;
    bubble.Update();
    assert(bubble.lifetime && bubble.scale.y == 1.15f && !bubble.channels.alpha);
    bubble.Update();
    assert(!bubble.lifetime && bubble.sequence_time == 1);
}

void TestDivePause(Fixture& test) {
    Suwako& actor = test.actor;
    SuwakoObject& halo = Hold(actor, 815, 12);
    halo.channels.alpha = 90;
    halo.action_values[0] = 0.25f;
    halo.scale.x = 1;
    actor.hit_stop = 1;
    halo.sequence_time = 5;
    halo.Update();
    assert(halo.scale.x == 1.25f && halo.channels.alpha == 80 && halo.sequence_time == 5);
    actor.hit_stop = 0;
    halo.Update();
    assert(halo.sequence_time == 6 && halo.channels.alpha == 70);
    actor.action = 525;
    actor.sequence = 2;
    SuwakoObject& spin = Hold(actor, 816, 1);
    spin.rotation.z = 0;
    spin.Update();
    assert(!spin.lifetime && !spin.sequence_time && spin.rotation.z == 22.5f);
    SuwakoObject& light = Hold(actor, 817, 1);
    light.channels.alpha = 4;
    light.Update();
    assert(!light.lifetime && !light.sequence_time);
}

void TestFountainSpray(Fixture& test) {
    SuwakoObject& mist = Hold(test.actor, 820, 4, 0, 4);
    mist.channels.alpha = 5;
    mist.action_values[0] = 8;
    mist.rotation.z = 0;
    mist.Update();
    assert(mist.position.x == 104 && mist.rotation.z == 8 && !mist.channels.alpha);
    assert(mist.lifetime && mist.sequence_time == 1);
    SuwakoObject& chip = Hold(test.actor, 821, 6);
    chip.channels.alpha = 6;
    chip.rotation.z = 0;
    chip.action_values[0] = -5;
    chip.speed.y = 0;
    chip.Update();
    assert(chip.rotation.z == -5 && chip.speed.y == -0.2f && !chip.channels.alpha);
    SuwakoObject& splash = Hold(test.actor, 822, 7);
    splash.channels.alpha = 8;
    splash.position.y = 0;
    splash.speed.y = -1.5f;
    splash.Update();
    assert(splash.lifetime && splash.speed.y == 1.5f && splash.position.y == 1.5f);
    assert(!splash.channels.alpha && splash.sequence_time == 1);
}

void TestHandEffects(Fixture& test) {
    Suwako& actor = test.actor;
    actor.action = 500;
    actor.sequence = 1;
    SuwakoObject& hand = Hold(actor, 849, 0, 0, 0, 0, -1);
    hand.Update();
    assert(hand.position.x == 291 && hand.position.y == 144 && hand.lifetime);
    actor.sequence = 2;
    hand.Update();
    assert(!hand.lifetime && hand.sequence_time == 1);
    SuwakoObject& ring = Hold(actor, 850, 4, 0, 0.5f);
    ring.channels.alpha = 30;
    ring.scale.x = 1;
    ring.Update();
    assert(ring.scale.x == 1.5f && ring.scale.y == 1.5f && !ring.channels.alpha);
    SuwakoObject& jet = Hold(actor, 851, 1);
    jet.channels.alpha = 8;
    jet.speed.y = 0;
    jet.Update();
    assert(jet.lifetime && jet.speed.y == -0.2f && !jet.channels.alpha);
}

void TestRain(Fixture& test) {
    SuwakoObject& burst = Hold(test.actor, 852, 3);
    burst.channels.alpha = 10;
    burst.scale.x = 1;
    burst.action_values[0] = 0.5f;
    burst.Update();
    assert(burst.scale.x == 1.5f && !burst.channels.alpha && burst.sequence_time == 1);
    SuwakoObject& rain = Hold(test.actor, 853, 2);
    rain.scale.x = 1;
    rain.channels.alpha = 15;
    rain.Update();
    assert(rain.lifetime && rain.scale.x == 1.15f && !rain.channels.alpha);
    SuwakoObject& ring = Hold(test.actor, 854, 1);
    ring.channels.alpha = 12;
    ring.channels.blue = ring.channels.green = 50;
    ring.rotation.z = 0;
    ring.Update();
    assert(ring.rotation.z == 10 && ring.channels.blue == 38 && ring.channels.green == 38);
    assert(!ring.channels.alpha && ring.lifetime);
}

void TestBackgroundAndParticles(Fixture& test) {
    BackgroundManager background;
    g_BackgroundManager = &background;
    SuwakoObject& scroll = Hold(test.actor, 948, 0);
    scroll.action_values[0] = 2370;
    scroll.action_values[1] = 29.75f;
    scroll.Update();
    assert(!background.offset.x && background.offset.y == 1200 && !scroll.sequence_time);
    scroll.Update();
    assert(background.offset.y == 1230 && scroll.action_values[1] == 30);
    g_BackgroundManager = 0;
    SuwakoObject& spark = Hold(test.actor, 980, 1, 0, 5);
    assert(!spark.channels.alpha && spark.speed.y == 1);
    spark.Update();
    assert(spark.channels.alpha == 5 && spark.sequence_time == 1 && spark.parameters[0] == 3);
    spark.channels.alpha = 251;
    spark.Update();
    assert(spark.channels.alpha == 255 && spark.action_data[0] == 1);
    spark.Update();
    assert(spark.channels.alpha == 251);
}

void TestImpactDebris(Fixture& test) {
    SuwakoObject& chip = Hold(test.actor, 855, 2);
    chip.speed.y = 0;
    chip.channels.alpha = 10;
    chip.channels.red = chip.channels.green = 20;
    chip.Update();
    assert(chip.speed.y == -0.5f && chip.position.y == 59.5f);
    assert(chip.channels.red == 10 && chip.channels.green == 10 && !chip.channels.alpha);
    chip.Update();
    assert(!chip.lifetime && chip.sequence_time == 1);
    SuwakoObject& hit = Hold(test.actor, 856, 10);
    assert(hit.collision_limit == 1);
    hit.Update();
    hit.Update();
    assert(hit.lifetime && hit.sequence_time == 2);
    hit.Update();
    assert(!hit.lifetime && hit.sequence_time == 2);
}

void TestOrbEcho(Fixture& test) {
    SuwakoObject& core = Hold(test.actor, 860, 0);
    assert(test.pool.Active().size() == 3);
    SuwakoObject& echo = static_cast<SuwakoObject&>(*test.pool.Active().back());
    assert(echo.sequence == 4 && echo.linked_parent == &core);
    echo.duration = 1000;
    core.position.x = 310;
    core.position.y = 243;
    core.hit_stop = 2;
    echo.channels.alpha = 130;
    echo.rotation.z = 0;
    echo.Update();
    assert(echo.position.x == 310 && echo.position.y == 243 && echo.hit_stop == 2);
    assert(echo.channels.alpha == 110 && echo.rotation.z == -5);
    echo.Update();
    assert(echo.channels.alpha == 128);
    SuwakoObject& detached = Hold(test.actor, 860, 4);
    detached.Update();
    assert(!detached.lifetime && !detached.sequence_time);
}

void TestRisingGlow(Fixture& test) {
    SuwakoObject& orb = Hold(test.actor, 862, 0, 0, 90);
    orb.channels.alpha = 245;
    orb.Update();
    assert(orb.channels.alpha == 255 && !orb.action_data[0] && orb.position.x == 104);
    assert(orb.parameters[1] == 93);
    orb.Update();
    assert(orb.channels.alpha == 255 && orb.action_data[0] == 1);
    orb.action_data[0] = 58;
    orb.channels.alpha = 6;
    orb.Update();
    assert(orb.action_data[0] == 59 && orb.channels.alpha == 6);
    orb.Update();
    assert(orb.action_data[0] == 60 && !orb.channels.alpha && orb.lifetime);
    orb.Update();
    assert(!orb.lifetime && orb.sequence_time == 4);
    SuwakoObject& flash = Hold(test.actor, 869, 6);
    flash.channels.alpha = 6;
    flash.Update();
    assert(flash.channels.alpha == 1 && flash.scale.x == 4.05f && flash.lifetime);
    flash.Update();
    assert(!flash.lifetime && flash.sequence_time == 1);
}

void TestStoryDrill(Fixture& test) {
    g_Difficulty = 3;
    test.actor.action = 720;
    test.actor.sequence = 7;
    SuwakoObject& drill = Hold(test.actor, 910, 0);
    assert(drill.collision_limit == 20);
    drill.Update();
    assert(!drill.lifetime && !drill.sequence_time);
    SuwakoObject& burst = Hold(test.actor, 911, 1);
    burst.rotation.z = 20;
    burst.channels.alpha = 15;
    burst.channels.blue = burst.channels.green = 32;
    burst.Update();
    assert(burst.rotation.z == 30 && !burst.channels.alpha);
    assert(burst.channels.blue == 17 && burst.channels.green == 17);
    burst.Update();
    assert(!burst.lifetime && burst.sequence_time == 1);
}

void TestStoryFlashes(Fixture& test) {
    SuwakoObject& glow = Hold(test.actor, 930, 4);
    glow.channels.alpha = 14;
    glow.sequence_time = 2;
    glow.Update();
    assert(glow.lifetime && glow.sequence_time == 3 && glow.channels.alpha == 14);
    glow.Update();
    assert(!glow.lifetime && glow.sequence_time == 3);
    SuwakoObject& orb = Hold(test.actor, 940, 4);
    orb.scale.x = 1;
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.scale.x == 1 && orb.scale.y == 1);
    assert(orb.collision_limit == 1 && orb.action_data[1] == 1);
    SuwakoObject& shard = Hold(test.actor, 941, 1);
    shard.position.y = 1280;
    shard.speed.y = 0;
    shard.Update();
    assert(shard.lifetime && shard.position.y == 1280.5f && shard.sequence_time == 1);
    shard.Update();
    assert(!shard.lifetime && shard.sequence_time == 1);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kSuwako, 24);
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    test.actor.bonus_condition = 0;
    test.actor.release_orbiting_shots = false;
    test.actor.bonus_orbs_fast = test.actor.bonus_orbs_active = false;
    test.actor.curse_type = test.actor.curse_time = 0;
    check(test);
    test.pool.ClearObjects();
}

}  // namespace

int main() {
    Run(TestDroplet);
    Run(TestStone);
    Run(TestSurface);
    Run(TestOrbitRelease);
    Run(TestSplash);
    Run(TestCurse);
    Run(TestCurseField);
    Run(TestBonusOrb);
    Run(TestSpray);
    Run(TestClosingWave);
    Run(TestOrbitingJets);
    Run(TestStoryClock);
    Run(TestRisingGround);
    Run(TestScrollingBackground);
    Run(TestRelay);
    Run(TestLeaf);
    Run(TestGuard);
    Run(TestFlight);
    Run(TestExpandingLight);
    Run(TestLightThresholds);
    Run(TestWideStrike);
    Run(TestFlameMinimums);
    Run(TestFlakeGravity);
    Run(TestJetSpray);
    Run(TestDivePause);
    Run(TestFountainSpray);
    Run(TestHandEffects);
    Run(TestRain);
    Run(TestBackgroundAndParticles);
    Run(TestImpactDebris);
    Run(TestOrbEcho);
    Run(TestRisingGlow);
    Run(TestStoryDrill);
    Run(TestStoryFlashes);
    return 0;
}
