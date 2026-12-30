#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/marisa.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<MarisaObject>::~CHandleManagerEx();
void Marisa::Update() { assert(false); }
void Marisa::InitializeAction() { assert(false); }
void Marisa::HandleInput() { assert(false); }
void Marisa::CpuInput() { assert(false); }
void Marisa::StoryInput() { assert(false); }
bool Marisa::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Marisa, MarisaObject> Fixture;

// Start through the real action initializer, then hold the synthetic frame
// for the duration of a test unless it needs an animation transition.
MarisaObject& Hold(Marisa& actor, short action, int sequence, float angle = 0,
                  float speed = 4, float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    MarisaObject& object = CreateAtTestPoint<MarisaObject>(actor, action, args, 1);
    object.duration = 1000;
    return object;
}

class Effects : public IEffectManager {
public:
    Effects() : count(0) {}
    virtual void Load(const char*, unsigned int) { assert(false); }
    virtual void Clear() { assert(false); }
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        assert(id == 127 && x == 100 && y == 0 && layer == -1 && owner);
        assert(direction == (count % 2 ? -1 : 1));
        ++count;
        return 0;
    }
    virtual void ClearObjects() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Draw(char) { assert(false); }
    virtual void Reserved() { assert(false); }
    virtual void Detach(AnimationObject*) {}
    int count;
} effects;

void TestShot(Fixture& test) {
    test.actor.sounds[41] = 91;
    MarisaObject& star = Hold(test.actor, 800, 0);
    star.Update();
    assert(star.action_data[0] == 1 && star.collision_limit == 1);
    assert(star.position.x == 104.2f && star.speed.x == 4.2f && star.position.y == 60);
    star.collision = AttackObject::kBlocked;
    star.Update();
    assert(!star.lifetime && star.sequence_time == 2 && star.speed.x == 4.4f);
    assert(played_sound == 91 && test.pool.Active().size() == 8);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 6; ++i) {
        assert((*++it)->sequence == 7 && (*it)->position.x == 104.2f);
    }
    assert((*++it)->sequence == 8);

    MarisaObject& canceled = Hold(test.actor, 800, 1);
    canceled.collision = AttackObject::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && !canceled.sequence_time && !canceled.action_data[0]);
}

void TestSpark(Fixture& test) {
    MarisaObject& spark = Hold(test.actor, 800, 7);
    spark.parameters[1] = 4;
    spark.channels.alpha = 5;
    spark.Update();
    // The spark also passes through the common movement at the end of action 800.
    assert(spark.position.x == 108 && spark.parameters[1] == 3.6f);
    assert(!spark.channels.alpha && spark.lifetime == 1 && spark.sequence_time == 1);
    spark.Update();
    assert(!spark.lifetime && spark.sequence_time == 1 && spark.position.x == 111.6f);
}

void TestHomingBurst(Fixture& test) {
    for (int charged = 0; charged < 2; ++charged) {
        MarisaObject& shot = Hold(test.actor, 801, charged);
        shot.sequence_time = 1;
        shot.collision = AttackObject::kBlocked;
        shot.Update();
        assert(!shot.lifetime && shot.parameters[1] == 4.5f);
        assert(test.pool.Active().size() == 15);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        MarisaObject& blast = *static_cast<MarisaObject*>(*++it);
        assert(blast.sequence == 3 + charged && blast.collision_limit == 3 + 2 * charged);
        for (int i = 0; i < 12; ++i) {
            assert((*++it)->sequence == 5);
        }
        assert((*++it)->sequence == 6 + charged);
        blast.duration = 1000;
        blast.collision = AttackObject::kBlocked;
        blast.action_data[2] = charged ? 10 : 5;
        blast.Update();
        assert(!blast.collision && !blast.action_data[2]);
        test.pool.ClearObjects();
    }
}

void TestComet(Fixture& test) {
    MarisaObject& comet = Hold(test.actor, 802, 0);
    comet.position.y = 0;
    comet.Update();
    assert(!comet.lifetime && !comet.sequence_time && test.pool.Active().size() == 19);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 1);
    for (int i = 0; i < 16; ++i) {
        assert((*++it)->sequence == 2 + i / 8);
    }
    assert((*++it)->sequence == 4);
    for (int j = 2; j < 4; ++j) {
        MarisaObject& spark = Hold(test.actor, 802, j);
        spark.parameters[1] = 0.75f;
        spark.channels.alpha = 4;
        spark.Update();
        assert(!spark.lifetime && !spark.sequence_time);
        assert(spark.parameters[1] == (j == 2 ? 0.25f : 0.5f));
    }
}

void TestBeam(Fixture& test) {
    MarisaObject& beam = Hold(test.actor, 803, 0);
    test.actor.action = 411;
    test.actor.sequence = 1;
    beam.Update();
    assert(beam.position.x == 444 && beam.position.y == 145);
    test.actor.action = 415;
    beam.Update();
    assert(beam.position.x == 448 && beam.position.y == 164);
    test.actor.sequence = 5;
    beam.Update();
    assert(beam.sequence == 2 && !beam.collision_limit);
    beam.sequence_time = 40;
    beam.Update();
    assert(!beam.lifetime && beam.sequence_time == 40);
    MarisaObject& tip = Hold(test.actor, 803, 5);
    tip.Update();
    assert(!tip.lifetime && !tip.sequence_time);
}

void TestRings(Fixture& test) {
    MarisaObject& slow = Hold(test.actor, 811, 2);
    slow.sequence_time = 10;
    slow.Update();
    assert(slow.scale.x == 2 && slow.scale.y == 2 && slow.channels.alpha == 255);
    slow.Update();
    assert(slow.channels.alpha == 247 && slow.channels.red == 247 && slow.channels.blue == 255);
    MarisaObject& fast = Hold(test.actor, 811, 4);
    fast.channels.alpha = 20;
    fast.Update();
    assert(!fast.lifetime && !fast.sequence_time && fast.channels.alpha == 20);
    MarisaObject& dust = Hold(test.actor, 811, 5);
    dust.Update();
    assert(dust.parameters[1] == 3.5f && dust.position.x == 104);
    assert(dust.channels.alpha == 245 && dust.channels.red == 235);
}

void TestBroom(Fixture& test) {
    MarisaObject& brush = Hold(test.actor, 812, 0);
    test.actor.action = 511;
    test.actor.sequence = 1;
    brush.collision = AttackObject::kBlocked;
    brush.Update();
    assert(test.actor.collision == AttackObject::kBlocked && brush.action_data[0] == 1);
    assert(brush.sequence_time == 1 && test.pool.Active().back()->sequence == 3);
    test.actor.hit_stop = 2;
    brush.Update();
    assert(brush.sequence_time == 1 && brush.action_data[0] == 2);
    test.actor.sequence = 2;
    brush.Update();
    assert(!brush.lifetime && brush.sequence_time == 1);
}

void TestScatter(Fixture& test) {
    test.actor.skill_levels[9] = 3;
    MarisaObject& shot = Hold(test.actor, 817, 0);
    shot.sequence_time = 15;
    shot.Update();
    assert(!shot.lifetime && test.pool.Active().size() == 10);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 5);
    assert((*++it)->sequence == 6);
    assert((*++it)->sequence == 2);
    for (int i = 0; i < 6; ++i) {
        assert((*++it)->action == 820 && (*it)->sequence == 5);
    }
}

void TestBottle(Fixture& test) {
    test.actor.skill_levels[2] = 3;
    MarisaObject& bottle = Hold(test.actor, 820, 0);
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 7);
    bottle.position.y = 0;
    bottle.sequence_time = 1;
    bottle.Update();
    assert(!bottle.lifetime && !bottle.speed.x && !bottle.speed.y);
    assert(effects.count == 2 && test.pool.Active().size() == 16);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    assert((*++it)->sequence == 10);
    assert((*++it)->sequence == 6);
    float previous = -1;
    for (int i = 0; i < 12; ++i) {
        assert((*++it)->sequence == 5);
        assert((*it)->parameters[0] > previous && (*it)->parameters[0] < 30 * (i + 1));
        previous = (*it)->parameters[0];
    }
}

void TestFlames(Fixture& test) {
    test.actor.skill_levels[6] = 4;
    MarisaObject& root = Hold(test.actor, 821, 0, 3);
    root.Update();
    assert(root.sequence == 3 && root.action_data[0] == 1 && test.pool.Active().size() == 4);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 5 && (*it)->speed.y == 18);
    assert((*++it)->sequence == 7 && (*it)->layer == 1);
    assert((*++it)->sequence == 8 && (*it)->layer == -1);
    root.sequence_time = 18;
    root.action_data[0] = 4;
    root.Update();
    assert(!root.lifetime && root.action_data[0] == 5 && root.sequence_time == 18);
}

void TestFlask(Fixture& test) {
    MarisaObject& flask = Hold(test.actor, 822, 0, 4, -5);
    flask.action_data[4] = 2;
    flask.position.y = -1;
    flask.Update();
    assert(flask.action_data[4] == 1 && flask.speed.y == 4 && flask.position.y == 3);
    flask.sequence_time = 130;
    flask.position.x = 1281;
    flask.Update();
    assert(!flask.action_data[4] && flask.speed.x < 0);
    assert(flask.mode_color.red == 40 && flask.mode_color.blue == 40 && flask.mode_color.green == 40);
}

void TestStreamCharge(Fixture& test) {
    for (int i = 0; i < 2; ++i) {
        MarisaObject& charge = Hold(test.actor, static_cast<short>(825 + i), 4);
        test.actor.action = static_cast<short>(560 + i * 5);
        test.actor.sequence = 2;
        test.actor.frame = 2;
        charge.Update();
        assert(charge.position.x == 436 + 50 * i && charge.position.y == 145);
        test.actor.sequence = 3;
        charge.Update();
        assert(charge.lifetime == 1 - i && charge.sequence_time == 2 - i);
        if (!i) {
            test.actor.action = 564;
            charge.Update();
            assert(!charge.lifetime && charge.sequence_time == 2);
        }
    }
}

void TestFan(Fixture& test) {
    MarisaObject& fan = Hold(test.actor, 827, 4, 8);
    fan.action_values[0] = 160;
    fan.Update();
    assert(fan.position.x == 106.5f && fan.action_values[0] == 170);
    fan.Update();
    assert(!fan.lifetime && fan.sequence_time == 1 && test.pool.Active().size() == 12);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 1);
    assert((*++it)->sequence == 2);
    assert((*++it)->sequence == 3 && (*it)->position.y == 0);
    for (int i = 0; i < 8; ++i) {
        assert((*++it)->sequence == 7 && (*it)->parameters[0] == 45 * i);
    }
}

void TestOrbitSource(Fixture& test) {
    for (int sequence = 7; sequence <= 9; sequence += 2) {
        g_CommonCharacterPatterns[854][sequence].frames[0].x = 7;
        g_CommonCharacterPatterns[854][sequence].frames[0].y = 9;
    }
    MarisaObject& source = Hold(test.actor, 854, 0, -3, 6);
    test.actor.action = 0;
    source.action_values[0] = 0.5f;
    source.action_values[1] = 3;
    source.Update();
    assert(source.parameters[0] == 0 && source.parameters[1] == 6.5f);
    assert(source.action_values[0] == 0.25f && source.action_values[1] == 3);
    assert(source.action_data[0] == 1 && source.layer == -1);
    assert(test.pool.Active().back()->sequence == 5);
    source.Update();
    assert(source.channels.alpha == 249 && source.speed.y == -0.15f);
    assert(source.position.y == 59.85f && source.sequence_time == 2);
}

void TestShootingStar(Fixture& test) {
    MarisaObject& star = Hold(test.actor, 861, 0);
    star.rotation.z = 10;
    star.Update();
    assert(star.rotation.z == 15 && star.action_values[0] == 5.1f);
    assert(star.parameters[1] == 5 && star.position.x == 105 && star.sequence_time == 1);
    assert(test.pool.Active().size() == 4 && test.pool.Active().back()->sequence == 1);
    star.collision = AttackObject::kClashLost;
    star.Update();
    assert(!star.collision && !star.collision_limit && star.position.x == 111);
    star.collision = AttackObject::kBlocked;
    star.Update();
    assert(!star.lifetime && star.position.x == 111 && star.sequence_time == 2);
    assert(test.pool.Active().size() == 16 && test.pool.Active().back()->sequence == 2);
}

void TestRingImpact(Fixture& test) {
    MarisaObject& star = Hold(test.actor, 862, 0);
    star.position.y = 0;
    star.Update();
    assert(!star.lifetime && star.sequence_time == 0 && star.speed.y == 3.25f);
    assert(test.pool.Active().size() == 11 && test.pool.Active().back()->sequence == 3);
    MarisaObject& shock = Hold(test.actor, 862, 2);
    shock.channels.alpha = 15;
    shock.sequence_time = 2;
    shock.Update();
    assert(shock.lifetime && !shock.channels.alpha && shock.channels.red == 240);
    shock.Update();
    assert(!shock.lifetime && shock.sequence_time == 3);
}

void TestSatellite(Fixture& test) {
    Marisa& actor = test.actor;
    actor.orbit_time = 100;
    actor.orbit_mode = 2;
    actor.orbit_angle = 0;
    MarisaObject& star = Hold(actor, 865, 0, 0, 119);
    star.Update();
    assert(actor.orbit_mode == 1 && star.parameters[1] == 120);
    assert(star.position.x == 520 && star.position.y == 160);
    assert(test.pool.Active().size() == 4);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 8; i <= 10; ++i) {
        assert((*++it)->sequence == i && (*it)->position.x == 100 && (*it)->parameters[1] == 15);
    }
    actor.orbit_mode = 8;
    star.Update();
    assert(star.action_data[0] == 1 && test.pool.Active().size() == 6);
    assert(test.pool.Active().back()->sequence == 21);
    assert(static_cast<MarisaObject*>(test.pool.Active().back())->linked_parent == &star);
    star.Update();
    assert(test.pool.Active().size() == 6);
    actor.orbit_time = 0;
    star.Update();
    assert(!star.lifetime && star.sequence_time == 3 && test.pool.Active().size() == 8);
    assert(test.pool.Active().back()->sequence == 7);
}

void TestOrbitCenter(Fixture& test) {
    Marisa& actor = test.actor;
    actor.orbit_mode = 50;
    actor.orbit_time = 60;
    MarisaObject& center = Hold(actor, 865, 22, 0, 0);
    center.action_data[1] = 44;
    center.Update();
    assert(actor.orbit_locked && center.action_data[0] && center.action_data[1] == 45);
    assert(actor.orbit_center.x == 100 && actor.orbit_center.y == 60);
    center.position.x = actor.position.x;
    center.position.y = actor.position.y + 100;
    center.Update();
    assert(!center.lifetime && !actor.orbit_locked && !actor.orbit_mode);
}

void TestColumn(Fixture& test) {
    Marisa& actor = test.actor;
    actor.action = 619;
    actor.sequence = 3;
    MarisaObject& column = Hold(actor, 869, 11);
    assert(test.pool.Active().size() == 4);
    column.sequence_time = 1;
    column.Update();
    assert(column.position.x == 500 && column.position.y == 165 && !column.action_data[0]);
    actor.sequence = 4;
    column.Update();
    assert(column.sequence == 7 && !column.sequence_time && test.pool.Active().back()->sequence == 12);
    actor.sequence = 5;
    column.Update();
    assert(column.action_data[0] == 1 && column.channels.alpha == 255);
    column.Update();
    assert(column.channels.alpha == 245);
    actor.action = 0;
    MarisaObject& lost = Hold(actor, 869, 11);
    lost.sequence_time = 1;
    lost.Update();
    assert(lost.action_data[0] == 1 && lost.sequence_time == 1 && lost.position.x == 100);
}

void TestStoryStar(Fixture& test) {
    Marisa& actor = test.actor;
    actor.action = 710;
    actor.sequence = 1;
    CharacterFrameData frame;
    frame.effect_x = 11;
    frame.effect_y = -17;
    CharacterFrameData* saved = actor.attack_frame;
    actor.attack_frame = &frame;
    MarisaObject& star = Hold(actor, 900, 0);
    star.Update();
    assert(star.position.x == 416 && star.position.y == 77 && star.parameters[1] == 5);
    actor.sequence = 3;
    star.Update();
    assert(star.parameters[0] == 90 && star.action_data[0] == 1 && star.collision_limit == 1);
    star.collision = AttackObject::kBlocked;
    star.Update();
    assert(!star.lifetime && test.pool.Active().back()->sequence == 12);
    actor.attack_frame = saved;
}

void TestStoryArc(Fixture& test) {
    const int landings[] = {5, 5, 6, 7};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        MarisaObject& arc = Hold(test.actor, 910, 0);
        arc.sequence_time = 1;
        arc.position.y = -1;
        arc.speed.y = -3;
        if (level != 0) {
            arc.Update();
            assert(arc.lifetime && arc.speed.y == 3 && arc.action_data[0] == 1);
            arc.position.y = -1;
            arc.speed.y = -3;
        }
        arc.Update();
        assert(!arc.lifetime && test.pool.Active().size() == 10);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        assert((*++it)->sequence == landings[level]);
        assert((*++it)->sequence == 4 && (*it)->parameters[1] == 0.5f);
        assert(test.pool.Active().back()->sequence == 2);
        test.pool.ClearObjects();
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = 4;
    MarisaObject& invalid = Hold(test.actor, 910, 0);
    invalid.sequence_time = 1;
    invalid.Update();
    assert(!invalid.lifetime && invalid.sequence_time == 1);
#endif
}

void TestChargeSprite(Fixture& test) {
    // The two bounds on the owner action are reversed even for the intended actions.
    for (short id = 729; id <= 733; ++id) {
        test.actor.action = id;
        MarisaObject& charge = Hold(test.actor, 920, 4);
        charge.sequence_time = 1;
        charge.Update();
        assert(!charge.lifetime && charge.sequence_time == 1 && test.pool.Active().size() == 2);
        assert(test.pool.Active().back()->sequence == 5);
    assert(static_cast<MarisaObject*>(test.pool.Active().back())->linked_parent == &charge);
        test.pool.ClearObjects();
    }
}

void TestStoryBeam(Fixture& test) {
    // SetRect passes the negative texture origin to the shared sprite fixture.
    g_CommonCharacterPatterns[920][10].frames[0].x = 7;
    g_CommonCharacterPatterns[920][10].frames[0].y = 9;
    Marisa& actor = test.actor;
    actor.action = 731;
    actor.sequence = 2;
    CharacterFrameData frame;
    frame.effect_x = 30;
    frame.effect_y = -10;
    CharacterFrameData* saved = actor.attack_frame;
    actor.attack_frame = &frame;
    const int durations[] = {0, 30, 60, 120};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        MarisaObject& beam = Hold(actor, 920, 10, 0, 25, 1);
        beam.Update();
        assert(beam.action_values[0] == -20 && beam.action_values[1] == 25);
        assert(beam.parameters[1] == 28 && beam.position.x == 430 && beam.position.y == 70);
        assert(test.pool.Active().size() == (level ? 4 : 3));
        if (level) {
            CharacterObject* spark = test.pool.Active().back();
            assert(spark->sequence == 2 && spark->parameters[3] == durations[level]);
        }
        actor.sequence = 4;
        beam.Update();
        assert(beam.action_data[0] == 1 && beam.sequence_time == 2);
        beam.Update();
        assert(!beam.collision_limit && beam.scale.y == 0.85f);
        actor.sequence = 2;
        test.pool.ClearObjects();
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = 4;
    MarisaObject& invalid = Hold(actor, 920, 10, 0, 25, 1);
    invalid.Update();
    assert(!invalid.lifetime && !invalid.sequence_time);
#endif
    actor.attack_frame = saved;
}

void TestFlareAndGuard(Fixture& test) {
    Marisa& actor = test.actor;
    actor.action = 619;
    actor.sequence = 4;
    MarisaObject& flare = Hold(actor, 990, 0);
    flare.Update();
    assert(flare.position.x == 318 && flare.position.y == 192 && flare.sequence_time == 1);
    actor.sequence = 6;
    flare.Update();
    assert(!flare.lifetime && flare.sequence_time == 1);
    actor.action = 156;
    actor.guard_effect_active = 1;
    MarisaObject& guard = Hold(actor, 998, 0);
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 120);
    actor.action = 0;
    guard.Update();
    assert(!actor.guard_effect_active && guard.sequence == 1 && guard.channels.alpha == 245);
}

void TestEntrance(Fixture& test) {
    MarisaObject& actor = Hold(test.actor, 999, 0);
    actor.duration = 1;
    actor.speed.x = 4;
    actor.Update();
    assert(test.actor.position.x == 100 && actor.position.x == 104);
    assert(actor.sequence == 1 && !actor.sequence_time && actor.speed.x == 15 && actor.speed.y == 15);
    actor.duration = 1000;
    actor.Update();
    assert(test.actor.position.x == 104 && actor.position.x == 119 && actor.speed.y == 14.8f);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kMarisa, 25);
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
    g_EffectManager = &effects;
    Run(TestShot);
    Run(TestSpark);
    Run(TestHomingBurst);
    Run(TestComet);
    Run(TestBeam);
    Run(TestRings);
    Run(TestBroom);
    Run(TestScatter);
    Run(TestBottle);
    Run(TestFlames);
    Run(TestFlask);
    Run(TestStreamCharge);
    Run(TestFan);
    Run(TestOrbitSource);
    Run(TestShootingStar);
    Run(TestRingImpact);
    Run(TestSatellite);
    Run(TestOrbitCenter);
    Run(TestColumn);
    Run(TestStoryStar);
    Run(TestStoryArc);
    Run(TestChargeSprite);
    Run(TestStoryBeam);
    Run(TestFlareAndGuard);
    Run(TestEntrance);
    g_EffectManager = 0;
    return 0;
}
