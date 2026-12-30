#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/patchouli.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<PatchouliObject>::~CHandleManagerEx();
void Patchouli::Update() { assert(false); }
void Patchouli::InitializeAction() { assert(action == 71); }
void Patchouli::HandleInput() { assert(false); }
void Patchouli::CpuInput() { assert(false); }
void Patchouli::StoryInput() { assert(false); }
bool Patchouli::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Patchouli, PatchouliObject> Fixture;

// Start through the real action initializer, then hold the synthetic frame
// for the duration of a test unless it needs an animation transition.
PatchouliObject& Hold(Patchouli& actor, short action, int sequence, float angle = 0,
                     float speed = 4, float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    PatchouliObject& object = CreateAtTestPoint<PatchouliObject>(actor, action, args, 1);
    object.duration = 1000;
    return object;
}

void TestShot(Fixture& test) {
    test.actor.position.y = -40;
    g_CommonCharacterPatterns[800][0].frames.resize(3);
    PatchouliObject& shot = Hold(test.actor, 800, 0);
    shot.Update();
    assert(shot.trail && shot.collision_limit == 1 && shot.action_data[0] == 2);
    assert(shot.speed.x == 4 && shot.position.x == 104 && shot.position.y == 60);
    shot.frame = 1;
    shot.collision = AttackObject::kBlocked;
    shot.Update();
    assert(!shot.trail && !shot.speed.x && !shot.speed.y);
    assert(shot.frame == 2 && shot.action_data[0] == 2 && test.pool.Active().size() == 7);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 6; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.action == 800 && spark.sequence == 1 && spark.position.x == 104);
        assert(spark.parameters[1] >= 8 && spark.parameters[1] < 15);
    }
    shot.duration = 1000;
    shot.channels.alpha = 10;
    shot.Update();
    assert(!shot.channels.alpha && shot.lifetime && shot.action_data[0] == 4);
    shot.Update();
    assert(!shot.lifetime && shot.action_data[0] == 4);

    PatchouliObject& canceled = Hold(test.actor, 800, 0);
    canceled.collision = AttackObject::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && !canceled.trail && !canceled.sequence_time);
}

void TestShotGraze(Fixture& test) {
    PatchouliObject& disc = Hold(test.actor, 800, 2, 0, 2);
    disc.graze_count = 4;
    disc.collision = AttackObject::kGrazed;
    disc.Update();
    assert(disc.graze_count == 5 && !disc.collision_limit && disc.action_data[0] == 1);
    assert(disc.speed.x == 2 && disc.position.x == 102 && disc.channels.alpha == 235);
    assert(disc.rotation.z == 12.5f && disc.scale.x == 0.9f);
    assert(test.pool.Active().size() == 1);
}

void TestFallingShot(Fixture& test) {
    PatchouliObject& rock = Hold(test.actor, 801, 12, 5, -2);
    rock.position.y = 0;
    rock.sequence_time = 1;
    rock.Update();
    assert(rock.position.y == 0 && rock.speed.y == 0 && rock.speed.x == 3 && rock.position.x == 103);
    rock.sequence_time = 60;
    rock.Update();
    assert(rock.action_data[0] == 1 && !rock.collision_limit && rock.position.x == 103);
    assert(rock.sequence_time == 60 && test.pool.Active().size() == 9);
    assert(test.pool.Active().back()->sequence == 10);
    rock.Update();
    assert(rock.channels.alpha == 235 && rock.channels.green == 235 && rock.channels.blue == 235);
    assert(rock.position.x == 106 && rock.sequence_time == 61);
}

void TestFirePair(Fixture& test) {
    test.actor.skill_levels[0] = 4;
    PatchouliObject& shot = Hold(test.actor, 810, 6, 30);
    assert(test.pool.Active().size() == 2);
    shot.Update();
    assert(test.pool.Active().size() == 4);
    std::list<CharacterObject*>::reverse_iterator it = test.pool.Active().rbegin();
    assert((*it)->sequence == 7 && (*it)->direction == -1 && (*it)->parameters[0] == 0);
    ++it;
    assert((*it)->sequence == 7 && (*it)->direction == -1 && (*it)->parameters[0] == -30);
    shot.collision = AttackObject::kHitContact;
    shot.Update();
    assert(!shot.lifetime && test.pool.Active().size() == 6);
    assert(test.pool.Active().back()->sequence == 3);
}

void TestFollow(Fixture& test) {
    test.actor.action = 510;
    PatchouliObject& flame = Hold(test.actor, 812, 0, 20, 80);
    flame.collision = AttackObject::kHitContact;
    flame.action_data[0] = 9;
    flame.Update();
    assert(flame.position.x == 420 && flame.position.y == 140);
    assert(test.actor.collision == AttackObject::kHitContact && !flame.collision && !flame.action_data[0]);
    test.actor.action = 515;
    flame.Update();
    assert(!flame.lifetime && flame.sequence_time == 1);
}

void TestWaterColumn(Fixture& test) {
    test.actor.skill_levels[1] = 4;
    g_GroundHeight[100] = 15;
    PatchouliObject& marker = Hold(test.actor, 815, 4, 0, 4);
    marker.sequence_time = 4;
    marker.Update();
    assert(marker.lifetime == 1 && marker.sequence_time == 5 && test.pool.Active().size() == 1);
    marker.Update();
    assert(!marker.lifetime && test.pool.Active().size() == 8);
    PatchouliObject& column = *static_cast<PatchouliObject*>(*++test.pool.Active().begin());
    assert(column.sequence == 0 && column.scale.x == 3 && column.speed.y == 80);
    assert(column.mask && column.mask->position.y == 15);
    column.sequence_time = 30;
    column.Update();
    assert(column.sequence == 1 && !column.collision_limit && column.speed.y == 78);
    assert(column.position.y == 15 && test.pool.Active().size() == 10);
}

void TestBubbleRelease(Fixture& test) {
    test.actor.skill_levels[6] = 2;
    test.actor.sounds[13] = 71;
    PatchouliObject& bubble = Hold(test.actor, 816, 0);
    bubble.frame = 1;
    bubble.action_data[4] = 179;
    bubble.Update();
    assert(!bubble.lifetime && played_sound == 71 && test.pool.Active().size() == 19);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 18; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.sequence == (i < 12 ? 2 : 5));
        assert(spark.parameters[1] >= 10 && spark.parameters[1] < (i < 12 ? 15 : 25));
    }
}

void TestTenthBubble(Fixture& test) {
    test.actor.bubble_count = 9;
    PatchouliObject& bubble = Hold(test.actor, 817, 0, 0, 4, 30);
    bubble.collision = AttackObject::kArmoredHit;
    bubble.Update();
    assert(bubble.sequence == 1 && test.actor.bubble_count == 10 && !bubble.speed.x && !bubble.speed.y);
    PatchouliObject& trap = *static_cast<PatchouliObject*>(test.pool.Active().back());
    assert(trap.sequence == 3 && trap.position.x == 400 && trap.position.y == 160);
    bubble.duration = 1000;
    bubble.Update();
    assert(bubble.action_data[0] == 1);
    trap.duration = 1000;
    trap.sequence_time = 2;
    trap.Update();
    assert(!test.actor.bubble_count && trap.action_data[0] == 2 && trap.channels.alpha == 10);
    trap.Update();
    assert(!trap.lifetime);
}

void TestBubbleWall(Fixture& test) {
    // The reaction only needs a frame for the held action.
    (*test.actor.patterns)[71] = g_CommonCharacterPatterns[817];
    PatchouliObject& trap = Hold(test.actor, 817, 3);
    trap.collision = AttackObject::kHitContact;
    trap.position.x = 1241;
    trap.Update();
    assert(trap.action_data[0] == 1 && trap.speed.x == -3.9f);
    assert(trap.channels.alpha == 60 && test.actor.action == 71);
    assert(test.actor.recovery_delay == 60 && test.actor.hit_stop == 10);
    assert(test.actor.position.x == 1241 && test.actor.position.y == -40);
    trap.position.x = 1;
    trap.Update();
    assert(trap.speed.x < 0 && trap.position.x < 0);
    trap.sequence_time = 151;
    trap.Update();
    assert(trap.action_data[0] == 2 && test.actor.recovery_delay == 600 && test.actor.limit == 100);
    assert(!test.actor.bubble_count && test.pool.Active().size() == 13);
    test.actor.patterns->erase(71);
}

void TestWind(Fixture& test) {
    test.actor.action = 545;
    test.actor.sequence = 2;
    test.actor.sounds[15] = 73;
    PatchouliObject& charge = Hold(test.actor, 821, 0);
    charge.sequence_time = 1;
    charge.Update();
    assert(!charge.lifetime && played_sound == 73 && test.pool.Active().size() == 13);
    assert(charge.position.x == 500 && charge.position.y == 170);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 3; ++i) {
        CharacterObject& flash = **++it;
        assert(flash.sequence == 4 && flash.parameters[1] == 5 + 2 * i);
    }
    assert((*++it)->sequence == 3);
    for (int i = 0; i < 8; ++i) {
        CharacterObject& particle = **++it;
        assert(particle.sequence == 7 && particle.parameters[0] >= i * 45);
        assert(particle.layer == (particle.parameters[0] > 180 ? -1 : 1));
    }
}

void TestMirror(Fixture& test) {
    test.actor.action = 550;
    test.actor.sequence = 1;
    CharacterFrameData& frame = g_CommonCharacterPatterns[822]->frames[0];
    frame.effect_x = 11;
    frame.effect_y = 25;
    test.actor.attack_frame = &frame;
    PatchouliObject& mirror = Hold(test.actor, 822, 0);
    mirror.action_data[1] = 9;
    mirror.collision = AttackObject::kBlocked;
    mirror.Update();
    assert(mirror.position.x == 411 && mirror.position.y == 35);
    assert(!mirror.action_data[1] && !mirror.collision);
    test.actor.action_data[0] = 1;
    mirror.Update();
    assert(mirror.sequence == 1 && !mirror.sequence_time);
    test.actor.attack_frame = 0;
}

void TestShardRedirect(Fixture& test) {
    test.actor.skill_levels[3] = 1;
    test.actor.shard_redirect_time = 0;
    PatchouliObject& first = Hold(test.actor, 825, 3);
    PatchouliObject& second = Hold(test.actor, 825, 3);
    first.collision_limit = 1;
    second.collision_limit = 1;
    first.collision = AttackObject::kHitContact;
    first.Update();
    assert(test.actor.shard_redirect_time == 2 && first.action_data[0] == 1);
    assert(first.position.x == 104 && first.sequence == 3);
    second.Update();
    assert(second.sequence == 5 && !second.collision_limit && !second.collision);
    assert(!second.speed.x && !second.speed.y && !second.sequence_time);
    assert(test.pool.Active().size() == 4 && test.pool.Active().back()->sequence == 4);
}

void TestBlade(Fixture& test) {
    test.actor.action = 570;
    test.actor.sequence = 2;
    PatchouliObject& blade = Hold(test.actor, 827, 0, 90, 4, 2);
    blade.Update();
    assert(blade.action_data[1] == 1 && blade.action_values[2] == 1 && blade.sequence == 0);
    blade.Update();
    assert(blade.sequence == 2 && blade.mask && blade.mask->scale.x == 10 && blade.mask->scale.y == 10);
    assert(test.pool.Active().size() == 4 && test.pool.Active().back()->sequence == 7);
    blade.duration = 1000;
    blade.collision = AttackObject::kBlocked;
    blade.Update();
    assert(blade.sequence == 5 && blade.speed.x <= -6 && blade.speed.y >= 3);
    assert(test.pool.Active().back()->sequence == 8);
}

void TestRock(Fixture& test) {
    PatchouliObject& rock = Hold(test.actor, 830, 0, 0, 0, 1);
    rock.position.y = 1300;
    rock.Update();
    assert(rock.position.y == 1360 && !rock.parameters[3] && rock.mask);
    rock.Update();
    assert(rock.sequence == 1 && rock.position.y == 1300 && rock.speed.y == -20 && !rock.mask);
    rock.position.y = 70;
    rock.Update();
    assert(!rock.lifetime && test.pool.Active().size() == 11);
    assert(test.pool.Active().back()->sequence == 5 && test.pool.Active().back()->position.y == 20);
}

void TestMelee(Fixture& test) {
    test.actor.action = 307;
    test.actor.frame = 5;
    PatchouliObject& melee = Hold(test.actor, 848, 5);
    melee.action_data[1] = 7;
    melee.collision = AttackObject::kBlocked;
    melee.Update();
    assert(test.actor.collision == AttackObject::kBlocked && !melee.collision && !melee.action_data[1]);
    assert(melee.position.x == 104 && melee.parameters[1] == 2.5f);
    test.actor.action = 320;
    test.actor.hit_stop = 2;
    PatchouliObject& held = Hold(test.actor, 848, 9);
    held.Update();
    assert(!held.sequence_time && held.position.x == 522 && held.position.y == 193);
    test.actor.hit_stop = 0;
    held.Update();
    assert(held.sequence_time == 1);
}

void TestFireExplosion(Fixture& test) {
    test.actor.sounds[51] = 74;
    PatchouliObject& fire = Hold(test.actor, 850, 1, 90);
    fire.position.y = 0;
    fire.Update();
    assert(!fire.lifetime && played_sound == 74 && test.pool.Active().size() == 28);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 6);
    assert((*++it)->sequence == 2);
    assert((*++it)->sequence == 3);
    for (int i = 0; i < 16; ++i) {
        assert((*++it)->sequence == 4);
    }
    for (int angle = 0; angle < 360; angle += 45) {
        CharacterObject& ray = **++it;
        assert(ray.sequence == 5 && ray.parameters[0] >= angle && ray.parameters[0] < angle + 40);
        assert(ray.parameters[1] == 22);
    }
}

void TestPlanet(Fixture& test) {
    test.actor.action = 602;
    test.actor.sequence = 1;
    PatchouliObject& planet = Hold(test.actor, 852, 1);
    planet.Update();
    assert(planet.position.x == 550 && planet.position.y == 160);
    assert(planet.rotation.z == 15 && planet.scale.x == 0.1f && planet.scale.y == 0.1f);
    test.actor.sequence = 2;
    planet.Update();
    assert(planet.scale.x == 0.1f && planet.lifetime);
    planet.Update();
    assert(!planet.lifetime && !planet.scale.x && planet.action_data[0] == 1);
}

void TestSun(Fixture& test) {
    test.actor.action = 603;
    test.actor.sequence = 1;
    test.actor.sounds[54] = 75;
    PatchouliObject& sun = Hold(test.actor, 853, 0);
    sun.Update();
    assert(sun.sequence == 1 && sun.collision_limit == 99 && !sun.collision);
    assert(sun.position.x == 420 && sun.position.y == 60.5f && played_sound == 75);
    assert(sun.linked_children.size() == 8 && test.pool.Active().size() == 10);
    sun.duration = 1000;
    sun.sequence_time = 0;
    sun.Update();
    assert(sun.scale.x == 1 && sun.extra_box && sun.extra_box->box.x1 == -70);
    assert(sun.extra_box->box.y2 == 70 && test.pool.Active().size() == 13);
    test.actor.action = 613;
    sun.Update();
    assert(sun.action_data[0] == 1 && !sun.collision_limit && sun.channels.alpha == 229);
}

void TestWaterRing(Fixture& test) {
    test.actor.action = 604;
    test.actor.sequence = 1;
    PatchouliObject& ring = Hold(test.actor, 854, 0);
    ring.Update();
    assert(ring.action_data[1] == 1 && ring.action_data[2] == 1 && ring.linked_children.size() == 4);
    std::list<PatchouliObject*>::iterator it = ring.linked_children.begin();
    ++it;
    PatchouliObject& jet = **++it;
    assert(jet.sequence == 4 && jet.parameters[1] == 150 && jet.linked_children.size() == 2);
    jet.duration = 1000;
    jet.Update();
    assert(jet.extra_box && jet.extra_box->box.y1 == -64 && jet.layer == 1);
    jet.parameters[0] = 180;
    jet.Update();
    assert(jet.layer == -1);
    test.actor.sequence = 3;
    ring.Update();
    assert(ring.action_data[0] == 2 && ring.sequence_time == 1 && ring.channels.alpha == 255);
}

void TestElementVolley(Fixture& test) {
    test.actor.action = 540;
    test.actor.spell_605_time = 500;
    test.actor.sounds[60] = 76;
    PatchouliObject& element = Hold(test.actor, 855, 2);
    element.action_data[0] = 1;
    element.Update();
    assert(played_sound == 76 && test.pool.Active().size() == 18);
    assert(element.action_data[0] == 2 && element.action_data[1] == 1 && !element.channels.alpha);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 8; ++i) {
        assert((*++it)->sequence == 7);
    }
    for (int angle = 0; angle < 360; angle += 45) {
        CharacterObject& projectile = **++it;
        assert(projectile.sequence == 17 && projectile.parameters[0] == angle && projectile.parameters[1] == 35);
    }
    CharacterObject& last = **++it;
    assert(last.sequence == 17 && last.parameters[0] == 315 && last.parameters[1] == 35);
    element.action_data[1] = 209;
    element.Update();
    assert(element.action_data[0] == 1 && !element.action_data[1] && element.channels.alpha == 255);
    assert(test.pool.Active().size() == 27 && test.pool.Active().back()->sequence == 12);
    test.actor.spell_605_time = 0;
    element.Update();
    assert(element.action_data[0] == 3 && element.lifetime);
    element.Update();
    assert(!element.lifetime && test.pool.Active().size() == 36);
}

void TestShield(Fixture& test) {
    test.actor.action = 606;
    test.actor.sequence = 1;
    test.actor.spell_606_time = 500;
    test.actor.sounds[13] = 77;
    PatchouliObject& shield = Hold(test.actor, 856, 0);
    shield.frame = 1;
    shield.hp = -3000;
    shield.Update();
    assert(test.actor.strike_immunity == 3 && test.actor.projectile_immunity == 3 && !test.actor.card_gain_scale);
    assert(shield.position.x == 400 && shield.position.y == 160 && shield.action_data[1] == -3000);
    assert(!shield.sequence && shield.action_values[0] == 0.3f && test.actor.spell_606_time == 500);
    --shield.hp;
    shield.Update();
    assert(played_sound == 77 && !test.actor.spell_606_time && shield.sequence == 1);
    assert(test.pool.Active().size() == 13 && test.pool.Active().back()->sequence == 2);
    shield.channels.alpha = 19;
    shield.Update();
    assert(!shield.lifetime && test.actor.unknown_892 == 360);
}

void TestShieldShot(Fixture& test) {
    g_Difficulty = 3;
    PatchouliObject& shot = Hold(test.actor, 856, 3);
    shot.position.x = -1;
    shot.Update();
    assert(shot.action_data[0] == 1 && shot.channels.alpha == 235 && !shot.speed.x);
    assert(test.pool.Active().size() == 9);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 8; ++i) {
        CharacterObject& part = **++it;
        assert(part.action == 910 && part.sequence == (i < 4 ? 4 : 5));
    }
}

void TestSpiral(Fixture& test) {
    test.actor.sounds[0] = 78;
    PatchouliObject& spiral = Hold(test.actor, 857, 0);
    spiral.sequence_time = 30;
    spiral.Update();
    assert(spiral.position.x == 104 && spiral.position.y == 60 && spiral.parameters[0] == -3);
    assert(played_sound == 78 && test.pool.Active().size() == 4 && spiral.linked_children.size() == 1);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 4 && (*it)->parameters[1] == 7);
    assert((*++it)->sequence == 12 && (*it)->parameters[1] == 7);
    assert((*++it)->sequence == 2 && *it == spiral.linked_children.front());
    spiral.sequence_time = 360;
    spiral.Update();
    assert(!spiral.lifetime && spiral.linked_children.size() == 2 && test.pool.Active().size() == 18);
    assert(test.pool.Active().back()->sequence == 10);
}

void TestHealth(Fixture& test) {
    test.actor.max_hp = 1002;
    test.actor.spirit = 500;
    test.actor.card_gauge = 100;
    PatchouliObject& field = Hold(test.actor, 860, 0);
    field.channels.alpha = 255;
    field.position.x = 299;
    field.Update();
    assert(field.action_data[0] == 1 && field.position.x == 301 && test.actor.spirit == 500);
    field.Update();
    assert(field.position.x == 303 && test.actor.hp == 1002 && test.actor.spirit == 510);
    assert(test.actor.card_gauge == 103);
    field.action_data[1] = 499;
    field.Update();
    assert(field.action_data[0] == 2 && field.sequence_time == 2 && field.channels.alpha == 255);
    field.Update();
    assert(field.channels.alpha == 250 && test.actor.card_gauge == 103);
}

void TestDust(Fixture& test) {
    test.actor.sounds[63] = 79;
    g_Camera.shake_amplitude = 0;
    PatchouliObject& dust = Hold(test.actor, 861, 0);
    dust.position.y = 861;
    dust.Update();
    assert(!dust.lifetime && played_sound == 79 && g_Camera.shake_amplitude == 6);
    assert(test.pool.Active().size() == 6);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    CharacterObject& chain = **++it;
    assert(chain.sequence == 3 && chain.parameters[0] == 180);
    chain.sequence_time = 6;
    chain.Update();
    assert(test.pool.Active().size() == 10 && test.pool.Active().back()->position.x == 180);
    assert(test.pool.Active().back()->sequence == 5);
}

void TestEarthColumn(Fixture& test) {
    test.actor.sounds[17] = 80;
    g_Camera.shake_amplitude = 0;
    PatchouliObject& column = Hold(test.actor, 862, 0, -90, 100, 2);
    column.sequence_time = 25;
    column.Update();
    assert(played_sound == 80 && g_Camera.shake_amplitude == 5 && column.position.y == 160);
    assert(test.pool.Active().size() == 15);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    std::advance(it, 8);
    CharacterObject& next = **it;
    assert(next.action == 862 && next.parameters[3] == 3 && next.position.x == 250);
    assert(next.position.y == -512 && next.mask->position.y == 0);
}

void TestDetachedChain(Fixture& test) {
    PatchouliObject& trail = Hold(test.actor, 863, 4, -90);
    trail.Update();
    assert(trail.action_data[0] == 1 && !trail.parameters[0] && trail.parameters[1] == 20);
    assert(trail.position.x == 100 && trail.action_data[2] == 255);
    trail.Update();
    assert(trail.speed.x == 20 && trail.position.x == 140 && trail.position.y == 60);
    assert(trail.action_data[2] == 243 && trail.parameters[0] == -2);
}

void TestStoryOrbit(Fixture& test) {
    g_Difficulty = 3;
    PatchouliObject& parent = Hold(test.actor, 900, 3, 0, 80, 4);
    assert(parent.linked_children.size() == 4);
    PatchouliObject& first = *parent.linked_children.front();
    first.duration = 1000;
    first.Update();
    assert(first.position.x == 180 && first.position.y == 60);
    assert(first.action_data[1] >= 40 && first.action_data[1] < 65);
    CharacterObject& shot = *test.pool.Active().back();
    assert(shot.sequence == 2 && shot.parameters[3] == 210 && shot.collision_limit == 1);
    parent.action_data[0] = 1;
    first.collision = AttackObject::kBlocked;
    first.action_data[2] = 11;
    first.Update();
    assert(!first.collision && first.collision_limit == 1 && !first.action_data[2] && first.action_data[1] == 10);
    parent.action_data[0] = 2;
    first.Update();
    assert(!first.collision_limit && first.channels.alpha == 245 && first.channels.green == 245);
    assert(first.channels.blue == 245 && first.channels.red == 255);
}

void TestStoryRain(Fixture& test) {
    test.actor.action = 720;
    test.actor.sequence = 3;
    g_Difficulty = 2;
    PatchouliObject& rain = Hold(test.actor, 910, 3, 30, 80, -30);
    rain.sequence_time = 239;
    rain.Update();
    assert(rain.position.x == 480 && rain.position.y == 160 && !rain.action_data[0]);
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 1);
    assert(!test.pool.Active().back()->parameters[0] && test.pool.Active().back()->parameters[1] == 25);
    rain.Update();
    assert(test.pool.Active().size() == 3 && rain.action_data[0] == 1);
    rain.Update();
    assert(test.pool.Active().size() == 3 && rain.channels.alpha == 245 && rain.channels.blue == 255);
}

void TestStoryOrbs(Fixture& test) {
    g_Difficulty = 1;
    test.actor.sounds[62] = 81;
    PatchouliObject& first = Hold(test.actor, 920, 1);
    first.hp = -1;
    first.Update();
    assert(!first.lifetime && played_sound == 81 && test.pool.Active().size() == 6);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 3);
    for (int i = 0; i < 4; ++i) {
        CharacterObject& shot = **++it;
        assert(shot.sequence == 7 && shot.parameters[1] >= 9 && shot.parameters[1] < 14);
        assert(shot.position.x >= 0 && shot.position.x < 200 && shot.position.y >= -40 && shot.position.y < 160);
    }
    PatchouliObject& second = Hold(test.actor, 920, 2);
    second.sequence_time = 89;
    second.Update();
    assert(second.lifetime && test.pool.Active().size() == 7);
    second.Update();
    assert(!second.lifetime && test.pool.Active().size() == 12 && test.pool.Active().back()->sequence == 8);
}

void TestStoryAim(Fixture& test) {
    PatchouliObject& shot = Hold(test.actor, 920, 7, 0, 0.1f);
    shot.Update();
    assert(shot.action_data[0] == 1 && !shot.parameters[1] && !shot.sequence_time && shot.position.x == 100);
    for (int i = 0; i < 10; ++i) {
        shot.Update();
    }
    assert(shot.action_data[0] == 2 && shot.collision_limit == 1 && shot.action_values[2] == 0.3f);
    assert(shot.sequence_time == 9 && shot.rotation.z == shot.parameters[0]);
    shot.Update();
    assert(shot.parameters[1] == 0.75f && shot.sequence_time == 10);
    shot.collision = AttackObject::kBlocked;
    shot.Update();
    assert(shot.action_data[0] == 3 && !shot.collision_limit && shot.sequence_time == 10);
    shot.Update();
    assert(!shot.speed.x && !shot.speed.y && shot.channels.alpha == 240);
}

void TestOrbitOffset(Fixture& test) {
    CharacterFrameData& frame = g_CommonCharacterPatterns[970]->frames[0];
    frame.effect_x = 10;
    frame.effect_y = 20;
    test.actor.attack_frame = &frame;
    PatchouliObject& orbit = Hold(test.actor, 970, 0, 0, 20);
    orbit.Update();
    assert(orbit.position.x == 429 && orbit.position.y == 40 && orbit.action_data[0] == 2);
    assert(orbit.action_data[1] == 1 && orbit.channels.alpha == 250);
    orbit.channels.alpha = 5;
    orbit.Update();
    assert(!orbit.lifetime && orbit.channels.alpha == 5 && orbit.sequence_time == 1);
    test.actor.attack_frame = 0;
}

void TestGuard(Fixture& test) {
    test.actor.guard_effect_active = 1;
    test.actor.action = 156;
    PatchouliObject& guard = Hold(test.actor, 998, 0);
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 120 && guard.rotation.z == 1);
    test.actor.action = 150;
    guard.Update();
    assert(guard.position.y == 154);
    test.actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160);
    test.actor.action = 159;
    guard.Update();
    assert(guard.sequence == 1 && !test.actor.guard_effect_active && guard.channels.alpha == 245);
}

#ifndef TH123_MATCH_RETAIL_LAYOUT
void TestInvalidLevels(Fixture& test) {
    test.actor.skill_levels[1] = 5;
    PatchouliObject& marker = Hold(test.actor, 815, 4, 0, 4);
    marker.sequence_time = 5;
    marker.Update();
    assert(!marker.lifetime && test.pool.Active().size() == 1);
    g_Difficulty = 4;
    PatchouliObject& parent = Hold(test.actor, 900, 3, 0, 80, 1);
    PatchouliObject& orbit = *parent.linked_children.front();
    orbit.action_data[1] = 1;
    orbit.Update();
    assert(test.pool.Active().back()->sequence != 2);
    PatchouliObject& orb = Hold(test.actor, 920, 2);
    orb.sequence_time = 90;
    unsigned int count = test.pool.Active().size();
    orb.Update();
    assert(!orb.lifetime && test.pool.Active().size() == count + 1 && test.pool.Active().back()->sequence == 5);
}
#endif

void Run(void (*check)(Fixture&)) {
    Fixture test(kPatchouli, 25);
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
    Run(TestShotGraze);
    Run(TestFallingShot);
    Run(TestFirePair);
    Run(TestFollow);
    Run(TestWaterColumn);
    Run(TestBubbleRelease);
    Run(TestTenthBubble);
    Run(TestBubbleWall);
    Run(TestWind);
    Run(TestMirror);
    Run(TestShardRedirect);
    Run(TestBlade);
    Run(TestRock);
    Run(TestMelee);
    Run(TestFireExplosion);
    Run(TestPlanet);
    Run(TestSun);
    Run(TestWaterRing);
    Run(TestElementVolley);
    Run(TestShield);
    Run(TestShieldShot);
    Run(TestSpiral);
    Run(TestHealth);
    Run(TestDust);
    Run(TestEarthColumn);
    Run(TestDetachedChain);
    Run(TestStoryOrbit);
    Run(TestStoryRain);
    Run(TestStoryOrbs);
    Run(TestStoryAim);
    Run(TestOrbitOffset);
    Run(TestGuard);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    Run(TestInvalidLevels);
#endif
    return 0;
}
