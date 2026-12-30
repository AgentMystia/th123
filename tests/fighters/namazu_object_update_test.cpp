#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/namazu.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<NamazuObject>::~CHandleManagerEx();
void Namazu::Update() { assert(false); }
void Namazu::InitializeAction() { assert(false); }
void Namazu::HandleInput() { assert(false); }
void Namazu::CpuInput() { assert(false); }
void Namazu::StoryInput() { assert(false); }
bool Namazu::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Namazu, NamazuObject> Fixture;
typedef NamazuObject Object;
const CharacterId kActor = kNamazu;
const int kDrain = 6;

} // namespace

#include "butterfly_object_checks.h"

namespace {

void TestMine(Fixture& test) {
    for (int level = 2; level <= 4; ++level) {
        test.actor.skill_levels[8] = static_cast<char>(level);
        Object& mine = Hold(test, 812, 0);
        mine.sequence_time = 89;
        mine.Update();
        assert(mine.lifetime == 1 && test.pool.Active().size() == 1);
        mine.Update();
        assert(!mine.lifetime && test.pool.Active().size() == 6);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        Object& core = *static_cast<Object*>(*++it);
        assert(core.sequence == (level == 2 ? 1 : level + 1));
        for (int i = 0; i < 4; ++i) {
            assert((*++it)->sequence == (i < 2 ? 2 : 3));
        }
        core.duration = 1000;
        core.sequence_time = level == 2 ? 2 : level == 3 ? 4 : 10;
        core.Update();
        assert(!core.collision_limit && core.scale.x == 0.8f);
        test.pool.ClearObjects();
    }
}

void TestSteering(Fixture& test) {
    test.actor.action = 545;
    test.actor.sequence = 1;
    test.actor.input.horizontal = 1;
    test.actor.input.vertical = -1;
    Object& orb = Hold(test, 821, 0, 0, 0);
    orb.Update();
    assert(test.pool.Active().size() == 3);
    assert(orb.speed.x == 0.25f && orb.speed.y == 0.25f);
    Object& line = Last(test);
    assert(line.sequence == 1 && line.linked_parent == &orb);
    assert(line.parameters[0] == 144 && line.parameters[1] == 6);
    line.duration = 1000;
    line.Update();
    assert(line.trail && line.sequence_time == 1);
    test.actor.input.horizontal = test.actor.input.vertical = 0;
    orb.Update();
    assert(orb.speed.x == 0 && orb.speed.y == 0);
    test.actor.sequence = 3;
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.channels.alpha == 230);
    line.collision_limit = 0;
    line.Update();
    assert(line.action_values[0] == 230);
}

void TestEmitters(Fixture& test) {
    test.actor.action = 601;
    test.actor.sequence = 1;
    Object& aura = Hold(test, 851, 4);
    aura.Update();
    assert(aura.position.x == 505 && aura.position.y == 206);
    assert(aura.action_values[0] == 0.85f && aura.scale.x == 0);
    Object& pulse = Last(test);
    assert(pulse.sequence == 1 && pulse.trail);
    pulse.collision_limit = 0;
    pulse.Update();
    assert(!pulse.lifetime && Last(test).sequence == 2);

    Object& column = Hold(test, 854, 4);
    column.sequence_time = 20;
    column.Update();
    assert(column.action_data[1] == 1 && test.pool.Active().size() == 6);
    assert(Last(test).sequence == 3 && Last(test).layer == 1);
    assert(column.speed.x == 0.1f);
    column.action_data[1] = 209;
    column.Update();
    assert(column.action_data[0] == 2 && column.sequence_time == 21);
}

void TestShards(Fixture& test) {
    Object& rock = Hold(test, 900, 2);
    rock.position.y = 0;
    rock.speed.y = -1.75f;
    rock.Update();
    assert(rock.speed.y == 1.5f && rock.position.y == 1.5f && rock.channels.alpha == 249);
    Object& fading = Hold(test, 900, 4);
    test.actor.action = 70;
    fading.Update();
    assert(fading.action_data[0] == 1 && !fading.collision_limit && fading.channels.alpha == 255);
    fading.Update();
    assert(fading.channels.alpha == 242);
    Object& first = Hold(test, 900, 1, 0, 0.5f);
    Object& last = Hold(test, 981, 1, 0, 0.5f);
    first.duration = last.duration = 1;
    first.Update();
    last.Update();
    assert(first.sequence == 2 && last.sequence == 2 && first.lifetime && !last.lifetime);
}

void TestQuake(Fixture& test) {
    Object& debris = Hold(test, 910, 4);
    debris.position.y = 0;
    debris.speed.y = -1;
    debris.Update();
    assert(!debris.lifetime && test.pool.Active().size() == 5);
    assert(Last(test).action == 910 && Last(test).sequence == 3);
    Object& ripple = Hold(test, 910, 5);
    test.actor.action = 720;
    test.actor.sequence = 5;
    test.actor.direction = -1;
    g_GroundHeight[400] = 27;
    ripple.Update();
    assert(ripple.direction == -1 && ripple.position.x == 400 && ripple.position.y == 27);
    test.actor.sequence = 7;
    ripple.Update();
    assert(ripple.action_data[0] == 1 && ripple.channels.alpha == 255);
    ripple.Update();
    assert(ripple.channels.alpha == 240 && ripple.channels.green == 240 && ripple.channels.red == 240);
}

void TestFallingRock(Fixture& test) {
    Object& rock = Hold(test, 920, 0);
    rock.position.x = 1380;
    rock.Update();
    assert(rock.sequence == 1 && !rock.sequence_time && !rock.speed.x && !rock.speed.y);
    rock.duration = 1;
    rock.Update();
    assert(rock.sequence == 2 && !rock.lifetime);
    Object& hit = Hold(test, 920, 0);
    test.actor.action = 50;
    hit.Update();
    assert(hit.sequence == 1 && hit.position.x == 100 && !hit.speed.x);
}

void TestRicochet(Fixture& test) {
    g_Difficulty = 2;
    Object& rock = Hold(test, 930, 0, 0, 4, 100);
    rock.position.x = 1281;
    rock.position.y = 861;
    rock.speed.y = 3;
    rock.Update();
    assert(rock.speed.x == -4 && rock.speed.y == -3);
    assert(rock.position.x == 1277 && rock.position.y == 858);
    assert(test.pool.Active().size() == 3 && Last(test).sequence == 2);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    Object& child = *static_cast<Object*>(*++it);
    assert(child.sequence == 3 && child.linked_parent == &rock && child.parameters[3] == 20);
    child.duration = 1000;
    child.sequence_time = 20;
    child.Update();
    assert(child.action_data[0] == 1 && !child.collision_limit && child.channels.alpha == 255);
    child.Update();
    assert(child.channels.alpha == 245 && child.channels.red == 245 && child.channels.green == 245);
    rock.position.x = rock.position.y = -1;
    rock.Update();
    assert(rock.speed.x == 4 && rock.speed.y == 3);
    rock.sequence_time = 100;
    rock.Update();
    assert(rock.sequence == 1 && !rock.collision_limit && !rock.speed.x && !rock.speed.y);

    Object& seeker = Hold(test, 930, 4, 0, 1, 40);
    seeker.sequence_time = 40;
    seeker.Update();
    assert(seeker.sequence == 1 && !seeker.collision_limit && !seeker.speed.x);
    assert(Last(test).linked_parent == &seeker && Last(test).sequence == 5);
    Object& source = Hold(test, 930, 6, 0, 0, 90);
    source.sequence_time = 60;
    test.actor.sounds[4] = 73;
    source.Update();
    assert(!source.lifetime && played_sound == 73);
    Object& launch = Last(test);
    assert(launch.position.x == 700 && launch.position.y == 160 && launch.sequence == 0);
    assert(launch.parameters[1] == 5 && launch.parameters[3] == 90);
}

void TestRain(Fixture& test) {
    const float gravity[] = {0.1f, 0.075f, 0.05f};
    const float fall[] = {0.2f, 0.1f, 0.075f};
    const int spread[] = {50, 30, 20};
    for (int i = 0; i < 3; ++i) {
        Object& shard = Hold(test, static_cast<short>(940 + i), 4);
        SeedRandom(5489);
        RandomRange(50);
        float x = static_cast<float>(RandomRange(1280));
        float y_speed = RandomRange(spread[i]) * 0.1f + (i == 0 ? 3 : 2);
        float x_speed = RandomRange(7) - 3.0f;
        unsigned int next = RandomU32();
        SeedRandom(5489);
        shard.speed.x = 0;
        shard.position.y = 1281;
        shard.Update();
        assert(shard.mask && shard.mask->position.x == x && shard.position.x == x);
        assert(shard.action_data[0] == 1 && Near(shard.speed.y, -gravity[i]));
        shard.position.y = 0;
        shard.Update();
        assert(shard.action_data[0] == 2 && shard.channels.alpha == 242);
        assert(!shard.collision_limit && Near(shard.speed.y, y_speed - fall[i]));
        assert(shard.speed.x == x_speed && shard.mask->position.x == x);
        assert(RandomU32() == next);
    }
    Object& lift = Hold(test, 943, 5);
    lift.Update();
    assert(lift.speed.y == 0.25f && lift.position.y == 60.25f);
    Object& flash = Hold(test, 944, 0);
    flash.speed.x = 7;
    flash.Update();
    assert(flash.position.x == 100 && flash.channels.alpha == 240 && flash.scale.x == 1.2f);
}

void TestCountdown(Fixture& test) {
    // The countdown display is a common action outside the fixture's normal range.
    (*test.actor.patterns)[1203] = g_CommonCharacterPatterns[1002];
    Object& timer = Hold(test, 949, 0);
    test.actor.story_countdown = 11;
    test.actor.story_countdown_start = 1;
    timer.Update();
    assert(test.actor.story_countdown == 10 && test.actor.story_countdown_start == 60);
    assert(!capture.sound_count && test.pool.Active().size() == 1);
    test.actor.story_countdown_start = 1;
    timer.Update();
    assert(test.actor.story_countdown == 9 && capture.sound == 74 && capture.sound_count == 1);
    assert(!timer.sequence_time && test.pool.Active().size() == 2);
    Object& display = Last(test);
    assert(display.action == 1203 && display.sequence == 6 && display.layer == 3);
    assert(display.position.x == 320 && display.position.y == 130);
    test.actor.hp = 0;
    timer.Update();
    assert(test.actor.story_countdown_start == 60);
    test.actor.patterns->erase(1203);
}

void TestParticles(Fixture& test) {
    CharacterFrameData& frame = g_CommonCharacterPatterns[970]->frames[0];
    test.actor.attack_frame = &frame;
    frame.effect_x = 20;
    frame.effect_y = 5;
    Object& shard = Hold(test, 970, 1, 0, 100);
    shard.channels.alpha = 240;
    shard.Update();
    assert(shard.action_data[0] == 0 && shard.channels.alpha == 255);
    assert(shard.position.x == 515 && shard.position.y == 55);
    shard.Update();
    assert(shard.action_data[0] == 2 && shard.action_data[1] == 1 && shard.channels.alpha == 250);
    Object& spark = Hold(test, 971, 0);
    spark.action_values[0] = 2;
    float angle = spark.rotation.z;
    spark.Update();
    assert(spark.rotation.z == angle + 2 && spark.action_values[0] == 1.96f);
    assert(spark.position.x == 104 && spark.channels.alpha == 250);
    Object& emitter = Hold(test, 980, 0, 0, 2);
    emitter.Update();
    assert(Last(test).action == 980 && Last(test).sequence == 1 && !Last(test).channels.alpha);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3);
}

} // namespace

int main() {
    Run(TestRock);
    Run(TestSeeker);
    Run(TestSplit);
    Run(TestLink);
    Run(TestMine);
    Run(TestBeam);
    Run(TestBurst);
    Run(TestBurstExpansion);
    Run(TestOrbit);
    Run(TestSteering);
    Run(TestDust);
    Run(TestStrike);
    Run(TestRolling);
    Run(TestEmitters);
    Run(TestCloudDrain);
    Run(TestCloudRing);
    Run(TestSpellRocks);
    Run(TestShards);
    Run(TestQuake);
    Run(TestFallingRock);
    Run(TestRicochet);
    Run(TestRain);
    Run(TestCountdown);
    Run(TestParticles);
    Run(TestGuard);
    return 0;
}
