#include "object_setup_fixture.h"
#include "../battle/manager_stub.h"
#include "fighters/suika.h"

#include <list>

CBattleManagerBase* g_BattleManager;

namespace {

struct Impact {
    AttackObject* attacker;
    Character* target;
    int base_damage;
    int hits;
} impact;

class Battle : public ManagerStub<CBattleManagerBase> {
public:
    virtual void Load(MatchSetup*) { assert(false); }
};

} // namespace

void CBattleManagerBase::ApplyDamage(AttackObject* attacker, Character* target, int base_damage,
                                     int rate, short hits, bool scale) {
    assert(this == g_BattleManager && impact.attacker == attacker && impact.target == target);
    assert(rate == 700 && hits == 1 && scale);
    impact.base_damage = base_damage;
    ++impact.hits;
}

template CHandleManagerEx<SuikaObject>::~CHandleManagerEx();
void Suika::Update() { assert(false); }
void Suika::InitializeAction() { assert(false); }
void Suika::HandleInput() { assert(false); }
void Suika::CpuInput() { assert(false); }
void Suika::StoryInput() { assert(false); }
bool Suika::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Suika, SuikaObject> Fixture;
typedef SuikaObject Object;

Object& Hold(Fixture& test, short action, int sequence, float angle = 0,
             float speed = 4, float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    Object& o = CreateAtTestPoint<Object>(test.actor, action, args, 1);
    o.duration = 1000;
    return o;
}

Object& Last(Fixture& test) {
    return *static_cast<Object*>(test.pool.Active().back());
}

bool Near(float a, float b) {
    return std::fabs(a - b) < 0.0001f;
}

void TestBounce(Fixture& test) {
    Object& shot = Hold(test, 800, 0, 3, -35);
    shot.position.y = 1;
    shot.Update();
    assert(shot.position.x == 103 && shot.position.y == 31 && shot.speed.y == 30);
    shot.collision = Object::kHitContact;
    shot.Update();
    assert(!shot.lifetime && shot.sequence_time == 1 && test.pool.Active().size() == 3);
    assert(Last(test).action == 800 && Last(test).sequence == 2);
    Object& spark = Last(test);
    spark.channels.alpha = 12;
    spark.Update();
    assert(!spark.lifetime && spark.channels.alpha == 12);
    Object& burst = Hold(test, 800, 3);
    burst.collision = Object::kHitContact;
    burst.Update();
    assert(!burst.lifetime && Last(test).sequence == 6 && test.pool.Active().size() == 12);
}

void TestRing(Fixture& test) {
    Object& shot = Hold(test, 801, 0, 3, 1);
    shot.sequence_time = 29;
    shot.Update();
    assert(shot.speed.x == 2 && Near(shot.speed.y, 0.4f));
    assert(Last(test).sequence == 4 && test.pool.Active().size() == 2);
    shot.Update();
    assert(!shot.lifetime && shot.speed.x == 2.5f && shot.sequence_time == 30);
    assert(Last(test).sequence == 3 && test.pool.Active().size() == 22);
    Object& ring = Hold(test, 801, 1, 0, 2);
    ring.sequence_time = 60;
    ring.Update();
    assert(ring.parameters[1] == 2 && !ring.collision_limit && Near(ring.scale.x, 0.85f));
}

void TestSparks(Fixture& test) {
    Object& shot = Hold(test, 810, 0, 0, 6, 5);
    shot.Update();
    assert(shot.position.x == 106 && Last(test).sequence == 2);
    assert(test.pool.Active().size() == 7);
    shot.sequence_time = 5;
    shot.Update();
    assert(!shot.lifetime && shot.position.x == 106 && test.pool.Active().size() == 13);
    Object& canceled = Hold(test, 810, 4);
    canceled.collision = Object::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && canceled.sequence_time == 0);
}

void TestChain(Fixture& test) {
    test.actor.skill_levels[1] = 4;
    Object& flame = Hold(test, 811, 0);
    flame.collision = Object::kGrazed;
    flame.sequence_time = 6;
    flame.Update();
    assert(flame.collision == Object::kNoContact && flame.collision_limit == 2);
    Object& next = Last(test);
    assert(next.sequence == 3 && next.position.x == 200);
    next.sequence_time = 6;
    next.duration = 100;
    next.collision = Object::kClashLost;
    next.action_data[0] = 4;
    next.Update();
    assert(next.action_data[0] == 5 && next.collision_limit == 2);
    assert(Last(test).sequence == 4 && Last(test).position.x == 300);
    next.collision = Object::kClashLost;
    next.Update();
    assert(next.collision == Object::kClashLost && next.collision_limit == 2);
    Object& end = Hold(test, 811, 0);
    end.duration = 1;
    end.Update();
    assert(!end.lifetime && end.sequence == 1 && end.sequence_time == 0);
}

void TestKnockBack(Fixture& test) {
    Object& ball = Hold(test, 812, 0, 3, 4);
    ball.hp = 1;
    ball.Update();
    assert(Near(ball.speed.y, 3.9f) && ball.position.x == 103);
    ball.collision = Object::kHitContact;
    ball.Update();
    assert(ball.sequence == 4 && ball.speed.x == -4 && ball.speed.y == 10 && !ball.collision_limit);
    ball.position.y = 1;
    ball.speed.y = -1;
    ball.Update();
    assert(ball.sequence == 6 && ball.position.y == 0 && ball.speed.x == 0 && ball.speed.y == 0);
}

void TestVortex(Fixture& test) {
    test.actor.skill_levels[3] = 2;
    test.actor.recoil_x = 0;
    Object& orb = Hold(test, 813, 0, 4, 1);
    orb.sequence_time = 40;
    orb.Update();
    assert(orb.sequence == 1 && orb.action_data[1] == 100 && Near(orb.scale.x, 0.1f));
    assert(Last(test).sequence == 2 && test.actor.recoil_x == -0.25f);
    test.actor.action = 560;
    orb.Update();
    assert(orb.sequence_time == 101 && Near(orb.scale.x, 0.1f));
    test.actor.action = 0;
    orb.Update();
    assert(!orb.lifetime && orb.sequence_time == 101);
}

void TestFireImpact(Fixture& test) {
    Object& ball = Hold(test, 815, 0);
    ball.position.y = 0;
    ball.Update();
    assert(!ball.lifetime && test.pool.Active().size() == 9);
    assert(Last(test).sequence == 4 && Last(test).parameters[3] == 1);
    Object& spark = Hold(test, 815, 12);
    spark.channels.green = 127;
    spark.channels.alpha = 80;
    spark.Update();
    assert(!spark.channels.green && !spark.channels.blue && !spark.channels.alpha);
    spark.Update();
    assert(!spark.lifetime && spark.sequence_time == 1);
}

void TestFireCharge(Fixture& test) {
    test.actor.action = 505;
    test.actor.skill_levels[4] = 4;
    test.actor.action_data[1] = 0;
    Object& fire = Hold(test, 815, 7);
    fire.sequence_time = 30;
    fire.Update();
    assert(fire.sequence == 8 && fire.sequence_time == 0);
    assert(fire.position.x == 390 && fire.position.y == 310 && Last(test).sequence == 13);
    test.actor.action_data[1] = 1;
    const float speeds[] = {30, 12.5f, 12, 30, 37.5f, 40};
    for (int i = 0; i < 6; ++i) {
        Object& charge = Hold(test, 815, 7 + i % 3, 0, 0, i >= 3 ? 1.0f : 0.0f);
        charge.sequence_time = 1;
        charge.Update();
        assert(!charge.lifetime && Last(test).sequence == i % 3);
        assert(Last(test).parameters[1] == speeds[i] && Last(test).parameters[0] == 60);
    }
}

void TestDrift(Fixture& test) {
    Object& shot = Hold(test, 816, 0);
    shot.Update();
    assert(shot.position.x == 104 && Near(shot.parameters[1], 3.84f));
    assert(Last(test).sequence == 1 && Last(test).layer == -1);
    shot.sequence_time = 45;
    shot.Update();
    assert(shot.action_data[0] == 1 && shot.scale.x == 3 && shot.sequence_time == 45);
    shot.Update();
    assert(Near(shot.scale.x, 2.7f) && shot.channels.alpha == 240 && shot.sequence_time == 46);
}

void TestOrbit(Fixture& test) {
    test.actor.action_values[0] = 80;
    Object& ring = Hold(test, 817, 0);
    ring.Update();
    assert(ring.position.x == 480 && ring.position.y == 160 && Last(test).sequence == 1);
    test.actor.action_values[0] = 0;
    ring.Update();
    assert(!ring.lifetime && ring.sequence_time == 1);
    Object& spark = Hold(test, 817, 5);
    spark.channels.alpha = 220;
    spark.sequence_time = 9;
    spark.Update();
    assert(spark.channels.alpha == 250);
    spark.Update();
    assert(spark.channels.alpha == 255);
    spark.Update();
    assert(spark.channels.alpha == 250 && spark.position.x == 112);
}

void TestMistCloud(Fixture& test) {
    test.actor.skill_levels[7] = 4;
    Object& mist = Hold(test, 818, 0, 0, 0, 1);
    mist.sequence_time = 40;
    mist.Update();
    assert(mist.sequence == 1 && mist.action_data[1] == 145 && mist.sequence_time == 1);
    assert(test.pool.Active().size() == 3);
    Object& shot = Last(test);
    assert(shot.sequence == 7 && shot.parameters[1] == 19);
    shot.sequence_time = 15;
    shot.Update();
    assert(shot.sequence == 8 && !shot.sequence_time);
    shot.Update();
    assert(!shot.collision_limit && shot.speed.x == 0 && shot.speed.y == 0);
    assert(shot.channels.alpha == 235 && shot.channels.blue == 255);
    test.actor.action = 566;
    mist.Update();
    assert(mist.sequence_time == 146);
}

void TestFlake(Fixture& test) {
    Object& cloud = Hold(test, 820, 2, 0, 0.005f);
    cloud.channels.alpha = 5;
    cloud.Update();
    assert(Near(cloud.scale.x, 1.005f) && cloud.scale.x == cloud.scale.y);
    assert(cloud.parameters[1] == 0.01f && !cloud.channels.alpha && cloud.lifetime);
    cloud.Update();
    assert(!cloud.lifetime && cloud.sequence_time == 1);
    Object& flake = Hold(test, 820, 3);
    flake.position.y = -1;
    flake.speed.y = -1.25f;
    flake.Update();
    assert(flake.speed.y == 1.5f && flake.position.y == 0.5f);
}

void TestLayerImpact(Fixture& test) {
    const size_t counts[] = {17, 17, 21, 23, 25};
    for (int i = 0; i <= 4; ++i) {
        test.actor.skill_levels[9] = static_cast<signed char>(i);
        Object& ball = Hold(test, 821, 0);
        ball.sequence_time = 2;
        ball.position.y = 0;
        ball.Update();
        assert(!ball.lifetime && test.pool.Active().size() == counts[i]);
        assert(Last(test).sequence == (i >= 2 ? 6 : 5));
        test.pool.ClearObjects();
    }
    Object& flash = Hold(test, 821, 5);
    flash.sequence_time = 10;
    flash.Update();
    assert(Near(flash.scale.x, 1.2f) && Near(flash.scale.y, 1.4f));
    assert(flash.action_values[0] == 0.05f && Near(flash.action_values[1], 0.3f));
    assert(flash.channels.alpha == 240);
}

void TestSeekMist(Fixture& test) {
    test.actor.skill_levels[10] = 4;
    Object& mist = Hold(test, 822, 0);
    mist.Update();
    assert(mist.parameters[1] == 4.5f && Near(mist.scale.x, 0.2f));
    assert(Last(test).sequence == 1 && !Last(test).parameters[1]);
    mist.collision = Object::kHitContact;
    mist.Update();
    assert(!mist.lifetime && test.pool.Active().size() == 14);
    assert(Last(test).sequence == 1 && Last(test).parameters[1] >= 3);
}

void TestDrawMist(Fixture& test) {
    test.actor.action = 571;
    test.actor.sequence = 1;
    test.actor.recoil_x = 0;
    Object& mist = Hold(test, 823, 0, 0, 0.25f);
    mist.Update();
    assert(mist.position.x == 400 && mist.position.y == 160 && Last(test).sequence == 1);
    assert(mist.action_values[0] == 0.25f && test.actor.recoil_x == -0.25f);
    test.actor.sequence = 2;
    mist.Update();
    assert(!mist.lifetime && mist.action_data[0] == 1);
    Object& particle = Hold(test, 823, 2);
    particle.channels.alpha = 225;
    particle.Update();
    assert(particle.channels.alpha == 255 && !particle.action_data[0] && particle.position.x == 454);
    particle.Update();
    assert(particle.action_data[0] == 1 && Near(particle.position.x, 453.68f));
}

void TestFollow(Fixture& test) {
    test.actor.action = 321;
    Object& trail = Hold(test, 848, 5);
    trail.Update();
    assert(trail.lifetime && trail.position.x == 400 && trail.position.y == 60);
    test.actor.action = 304;
    trail.Update();
    assert(!trail.lifetime && trail.sequence_time == 1);
    Object& next = Hold(test, 848, 6);
    next.Update();
    assert(next.lifetime && next.position.x == 400 && next.position.y == 60);
    Object& spark = Hold(test, 848, 1);
    spark.sequence_time = 11;
    spark.Update();
    assert(spark.channels.alpha == 255);
    spark.Update();
    assert(spark.channels.alpha == 243 && spark.channels.green == 243);
}

void TestGather(Fixture& test) {
    test.actor.action = 600;
    test.actor.action_data[0] = 50;
    test.actor.sequence = 2;
    Object& orb = Hold(test, 850, 0);
    orb.Update();
    assert(orb.position.x == 444 && orb.position.y == 187 && orb.ignore_time_stop);
    Object& child = Last(test);
    assert(child.linked_parent == &orb && child.layer == -1);
    child.position.x = 519;
    child.position.y = 187;
    child.Update();
    assert(child.action_data[0] == 1 && child.action_values[0] == 75);
    test.actor.frame = 6;
    test.actor.action_data[0] = 51;
    orb.sequence_time = 3;
    orb.Update();
    assert(orb.position.x == 393 && orb.position.y == 215 && test.pool.Active().size() == 2);
    child.Update();
    assert(child.position.x == 468 && child.position.y == 215);
    test.actor.action = 0;
    orb.Update();
    assert(!orb.lifetime && orb.action_data[0] == 2);
    Object& loose = Hold(test, 850, 1);
    loose.Update();
    assert(!loose.ignore_time_stop && loose.action_data[1] == 1 && loose.channels.alpha == 250);
    float x = loose.speed.x;
    float y = loose.speed.y;
    loose.Update();
    assert(loose.speed.x == x && Near(loose.speed.y, y - 0.2f));
}

void TestSpellFlash(Fixture& test) {
    test.actor.action = 601;
    test.actor.sequence = 3;
    test.actor.frame = 2;
    Object& light = Hold(test, 851, 0);
    light.Update();
    assert(light.channels.alpha == 10 && light.channels.red == 10 && light.position.x == 400);
    test.actor.action = 604;
    light.Update();
    assert(!light.lifetime);
    Object& flash = Hold(test, 854, 0);
    flash.Update();
    assert(flash.channels.alpha == 10 && flash.channels.red == 255 && flash.position.y == 60);
    test.actor.frame = 3;
    flash.Update();
    assert(!flash.lifetime);
    Object& glow = Hold(test, 852, 0);
    glow.Update();
    assert(Near(glow.scale.x, 1.4f) && glow.channels.alpha == 240);
}

void TestThrowDamage(Fixture& test) {
    Battle battle;
    ObjectPlayer player(kSuika);
    player.player_index = 1;
    Suika target(&player);
    target.position.x = 850;
    target.position.y = 64;
    test.actor.opponent = &target;
    test.actor.action = 603;
    test.actor.action_data[0] = 100;
    g_BattleManager = &battle;
    for (int i = 0; i < 3; ++i) {
        test.actor.weather = i == 0 ? Character::kNoWeather : Character::kShortenOnCardUse;
        test.actor.weather_immunity = i == 2 ? 1 : 0;
        test.actor.sequence = 4;
        test.actor.frame = 0;
        target.action = 88;
        target.strike_immunity = target.projectile_immunity = 0;
        Object& orb = Hold(test, 853, 0);
        impact.attacker = &orb;
        impact.target = &target;
        impact.hits = 0;
        orb.Update();
        assert(orb.position.x == 495 && orb.position.y == 235 && Last(test).layer == 1);
        assert(target.strike_immunity == 2 && target.projectile_immunity == 2);
        test.actor.sequence = 5;
        test.actor.frame = 2;
        orb.Update();
        assert(orb.position.x == 850 && orb.position.y == 164);
        assert(orb.lifetime && orb.action_data[0] == 1 && !impact.hits);
        target.action = Character::kIdle;
        orb.Update();
        assert(!orb.lifetime && impact.hits == 1 && impact.base_damage == (i == 1 ? 6250 : 5000));
        test.pool.ClearObjects();
    }
    g_BattleManager = 0;
    test.actor.opponent = &test.actor;
}

void TestFlameWave(Fixture& test) {
    Object& wave = Hold(test, 855, 3);
    wave.collision_limit = 0;
    wave.collision = Object::kHitContact;
    wave.position.y = 0;
    wave.Update();
    assert(wave.position.x == 104 && wave.collision_limit == 1 && wave.collision == Object::kNoContact);
    assert(test.pool.Active().size() == 14 && wave.action_data[0] == -1);
    assert(Last(test).sequence == 1 && Last(test).layer == -1);
    wave.position.y = 1;
    wave.Update();
    assert(!wave.lifetime && wave.position.x == 104 && test.pool.Active().size() == 14);
    Object& trail = Hold(test, 855, 5, 0, 5, 5);
    trail.sequence_time = 5;
    trail.Update();
    assert(!trail.lifetime && Last(test).sequence == 7 && test.pool.Active().size() == 21);
}

void TestFormCloud(Fixture& test) {
    Object& mist = Hold(test, 856, 1);
    mist.Update();
    Object& cloud = Last(test);
    assert(cloud.sequence == 2 && cloud.parameters[1] >= 0.5f && cloud.parameters[1] <= 6.5f);
    cloud.duration = 1000;
    cloud.channels.alpha = 126;
    cloud.Update();
    assert(cloud.channels.alpha == 128 && !cloud.action_data[0]);
    cloud.Update();
    assert(cloud.channels.alpha == 123 && cloud.action_data[0] == 1);
    mist.sequence_time = 300;
    mist.Update();
    assert(!mist.lifetime && test.pool.Active().size() == 2);
}

void TestLayerSplit(Fixture& test) {
    Object& ball = Hold(test, 857, 0);
    ball.sequence_time = 2;
    ball.position.y = 0;
    ball.Update();
    assert(!ball.lifetime && test.pool.Active().size() == 25);
    // Each secondary ball creates a flash when its action starts.
    assert(Last(test).sequence == 1);
    Object& secondary = Hold(test, 857, 9);
    secondary.sequence_time = 2;
    secondary.position.y = 0;
    secondary.Update();
    assert(!secondary.lifetime && test.pool.Active().size() == 46);
    assert(Last(test).sequence == 6 && Last(test).parameters[0] == -110);
}

void TestEmbers(Fixture& test) {
    Object& emitter = Hold(test, 858, 3);
    emitter.sequence_time = 36;
    emitter.Update();
    assert(!emitter.lifetime && Last(test).sequence == 0 && emitter.position.x == 100);
    Object& glow = Hold(test, 858, 2);
    glow.scale.x = 1.6f;
    glow.Update();
    assert(glow.scale.x == 2 && glow.channels.alpha == 255);
    glow.Update();
    assert(glow.channels.alpha == 235 && glow.channels.green == 235);
    Object& spark = Hold(test, 862, 4, 0, 4, 1);
    spark.Update();
    assert(Last(test).action == 810 && Last(test).sequence == 2);
    Object& flake = Hold(test, 862, 6);
    flake.Update();
    assert(flake.channels.alpha == 250 && Near(flake.parameters[1], 3.92f));
}

void TestStoryVortex(Fixture& test) {
    test.actor.action = 710;
    test.actor.recoil_x = 0;
    g_Difficulty = 3;
    Object& pull = Hold(test, 900, 0);
    pull.scale.x = 1;
    pull.sequence_time = 2;
    pull.collision = Object::kHitContact;
    pull.action_data[1] = 14;
    pull.Update();
    assert(pull.position.x == 400 && pull.position.y == 160 && test.actor.recoil_x == -0.05f);
    assert(pull.collision_limit == 1 && pull.collision == Object::kNoContact && !pull.action_data[1]);
    assert(Last(test).sequence == 2 && Last(test).action == 900);
    Object& shot = Hold(test, 900, 2);
    shot.Update();
    assert(!shot.trail && shot.position.x == 104);
    shot.sequence_time = 60;
    shot.Update();
    assert(shot.sequence == 3 && !shot.sequence_time && shot.speed.x == 0);
    test.actor.action = 711;
    test.actor.recoil_x = 0;
    Object& push = Hold(test, 901, 0);
    push.sequence_time = 1;
    push.scale.x = 1;
    push.Update();
    assert(test.actor.recoil_x == 0.25f && Last(test).action == 901 && Last(test).sequence == 2);
    Object& outward = Hold(test, 901, 2);
    outward.Update();
    assert(!outward.trail && outward.position.x == 104);
    outward.sequence_time = 60;
    outward.Update();
    assert(outward.sequence == 2 && outward.position.x == 108);
    outward.collision = Object::kHitContact;
    outward.Update();
    assert(outward.sequence == 3 && outward.speed.x == 0);
}

void TestLayerRain(Fixture& test) {
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        Object& source = Hold(test, 910, 9);
        source.Update();
        assert(source.position.x == 104 && test.pool.Active().size() == 3);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        Object& ball = *static_cast<Object*>(*++it);
        assert(ball.sequence == 0 && ball.action == 910 && ball.parameters[1] >= 10 + 5 * i);
        assert(ball.parameters[1] < 15 + 5 * i && ball.parameters[0] >= -95 && ball.parameters[0] <= -86);
        ball.position.y = 0;
        ball.speed.y = 0;
        ball.sequence_time = 2;
        ball.duration = 100;
        ball.Update();
        assert(!ball.lifetime && test.pool.Active().size() == (i ? 16 : 12));
        assert(Last(test).sequence == (i ? 6 : 5));
        test.pool.ClearObjects();
    }
}

void TestStoryFlame(Fixture& test) {
    Object& glow = Hold(test, 920, 2);
    glow.Update();
    assert(glow.channels.alpha == 251 && Near(glow.position.x, 103.8f));
    const float steps[] = {0, -0.3f, -0.6f, -1};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        Object& source = Hold(test, 921, 0, 0, 4, 5);
        source.Update();
        assert(source.parameters[0] == steps[i] && Last(test).sequence == 2 && Last(test).action == 921);
        source.sequence_time = 5;
        source.Update();
        assert(!source.lifetime && source.sequence_time == 5);
    }
    Object& shot = Hold(test, 921, 4);
    shot.collision = Object::kHitContact;
    shot.Update();
    assert(shot.sequence == 5 && shot.channels.alpha == 245 && shot.position.y == 61);
}

void TestMistCore(Fixture& test) {
    Object& core = Hold(test, 930, 4);
    core.channels.alpha = 252;
    core.Update();
    assert(core.channels.alpha == 255 && core.collision_limit == 1 && core.action_data[0] == 1);
    assert(core.action_data[1] == 1 && Near(core.scale.x, 2.98f) && core.parameters[1] == 0.1f);
    core.collision = Object::kHitContact;
    core.Update();
    assert(!core.collision_limit && core.action_data[0] == 2 && Near(core.scale.x, 5.364f));
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        Object& mist = Hold(test, 930, 4);
        mist.action_data[0] = 1;
        mist.action_data[1] = static_cast<short>(118 + i * 60);
        mist.channels.alpha = 255;
        mist.Update();
        assert(mist.action_data[0] == 1);
        mist.Update();
        assert(mist.action_data[0] == 2 && Near(mist.scale.x, 5.4f) && mist.channels.alpha == 245);
    }
    Object& wisp = Hold(test, 930, 1);
    wisp.channels.alpha = 220;
    wisp.Update();
    assert(!wisp.action_data[0] && wisp.channels.alpha == 255);
    wisp.Update();
    assert(wisp.action_data[0] == 1 && wisp.channels.alpha == 251);
}

void TestStormImpact(Fixture& test) {
    const float duration[] = {90, 150, 180, 210};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        Object& shot = Hold(test, 940, i > 0 ? i - 1 : 0);
        shot.position.y = 0;
        shot.sequence_time = 1;
        shot.Update();
        assert(!shot.lifetime && test.pool.Active().size() == 10);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        Object& core = *static_cast<Object*>(*++it);
        assert(core.sequence == 14 && core.parameters[3] == duration[i]);
        assert(Last(test).sequence == 4);
        test.pool.ClearObjects();
    }
    test.actor.hp = 0;
    Object& stray = Hold(test, 940, 1);
    stray.Update();
    assert(stray.action_data[0] == 1 && !stray.sequence_time && stray.collision_limit == 1);
    stray.Update();
    assert(!stray.collision_limit && stray.channels.alpha == 249 && stray.channels.blue == 250);
}

void TestStormCharge(Fixture& test) {
    test.actor.action = 751;
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        test.actor.sequence = 1;
        Object& charge = Hold(test, 940, 7, 0, 0);
        charge.Update();
        assert(charge.position.x == 390 && charge.position.y == 310);
        assert(charge.linked_children.size() == (i < 2 ? 5 + i : 2));
        test.pool.ClearObjects();
    }
    const float speeds[] = {7, 8.5f, 10};
    test.actor.sequence = 2;
    test.actor.frame = 1;
    g_Difficulty = 1;
    for (int i = 0; i < 3; ++i) {
        Object& charge = Hold(test, 940, 7 + i, 0, 0);
        charge.Update();
        assert(!charge.lifetime && charge.linked_children.size() == 6 + i);
        assert(Last(test).sequence == i && Last(test).parameters[1] == speeds[i]);
        Object& orbit = *charge.linked_children.front();
        assert(orbit.sequence == 10);
        float distance = orbit.parameters[1];
        orbit.Update();
        assert(Near(orbit.parameters[1], distance * 0.9f) && orbit.channels.green == 235);
    }
}

void TestStormCore(Fixture& test) {
    Object& core = Hold(test, 940, 14, 0, 0, 2);
    core.speed.y = 1;
    core.action_data[1] = 4;
    core.collision = Object::kHitContact;
    core.Update();
    assert(core.speed.y == 0 && Near(core.scale.x, 0.655f));
    assert(core.extra_box && core.extra_box->box.x1 == -85 && core.extra_box->box.y2 == 85);
    assert(core.collision == Object::kNoContact && !core.action_data[1] && core.collision_limit == 1);
    core.Update();
    assert(!core.action_data[0]);
    core.Update();
    assert(core.action_data[0] == 1 && core.collision_limit == 1);
    core.Update();
    assert(!core.collision_limit && core.channels.alpha == 250 && core.channels.blue == 250);
    Object& flash = Hold(test, 940, 16);
    flash.channels.alpha = 250;
    flash.Update();
    assert(flash.channels.alpha == 4 && !flash.action_data[0]);
    flash.Update();
    assert(flash.channels.alpha == 255 && flash.action_data[0] == 1);
    flash.Update();
    assert(flash.channels.alpha == 250);
    Object& ray = Hold(test, 940, 17);
    ray.Update();
    assert(ray.action_data[0] == 1 && !ray.collision_limit && !ray.speed.x && ray.scale.x == 4);
    ray.Update();
    assert(ray.channels.alpha == 245 && Near(ray.scale.x, 3.6f));
}

void TestParticles(Fixture& test) {
    Object& source = Hold(test, 980, 0, 0, 2);
    source.Update();
    assert(Last(test).action == 980 && Last(test).sequence == 1 && Last(test).channels.alpha == 0);
    source.Update();
    source.Update();
    assert(!source.lifetime && source.sequence_time == 3 && test.pool.Active().size() == 2);
    Object& mist = Hold(test, 999, 0, 0, 0.5f);
    mist.sequence_time = 5;
    mist.Update();
    assert(mist.parameters[1] == 1 && mist.channels.alpha == 252 && mist.position.x == 101);
    Object& light = Hold(test, 999, 1, 0, 0.5f);
    light.sequence_time = 2;
    light.Update();
    assert(Near(light.parameters[1], 0.475f) && light.channels.alpha == 243);
}

void TestGuard(Fixture& test) {
    test.actor.guard_effect_active = 1;
    Object& guard = Hold(test, 998, 0);
    const int height[] = {154, 154, 154, 154, 120, 120, 120, 120, 160};
    for (short i = 0; i < 9; ++i) {
        test.actor.action = 150 + i;
        guard.Update();
        assert(guard.position.x == 457 && guard.position.y == height[i]);
    }
    test.actor.action = 159;
    guard.Update();
    assert(guard.sequence == 1 && !test.actor.guard_effect_active);
    assert(guard.channels.alpha == 245 && guard.rotation.z == 50);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kSuika, 20);
    test.actor.action = 0;
    test.actor.giant_time = 0;
    test.actor.spirit_drain_time = 0;
    test.actor.mist_active = false;
    test.actor.sequence = test.actor.frame = test.actor.frame_time = 0;
    test.actor.sequence_time = test.actor.hit_stop = test.actor.time_stop = 0;
    CharacterFrameData point;
    point.effect_x = 20;
    point.effect_y = 12;
    point.secondary_effect_x = 32;
    point.secondary_effect_y = -20;
    test.actor.attack_frame = &point;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    g_Camera.left = 0;
    g_Camera.right = 1280;
    g_Camera.top = 960;
    check(test);
    test.pool.ClearObjects();
    test.actor.attack_frame = 0;
}

} // namespace

int main() {
    Run(TestBounce);
    Run(TestRing);
    Run(TestSparks);
    Run(TestChain);
    Run(TestKnockBack);
    Run(TestVortex);
    Run(TestFireImpact);
    Run(TestFireCharge);
    Run(TestDrift);
    Run(TestOrbit);
    Run(TestMistCloud);
    Run(TestFlake);
    Run(TestLayerImpact);
    Run(TestSeekMist);
    Run(TestDrawMist);
    Run(TestFollow);
    Run(TestGather);
    Run(TestSpellFlash);
    Run(TestThrowDamage);
    Run(TestFlameWave);
    Run(TestFormCloud);
    Run(TestLayerSplit);
    Run(TestEmbers);
    Run(TestStoryVortex);
    Run(TestLayerRain);
    Run(TestStoryFlame);
    Run(TestMistCore);
    Run(TestStormImpact);
    Run(TestStormCharge);
    Run(TestStormCore);
    Run(TestParticles);
    Run(TestGuard);
    return 0;
}
