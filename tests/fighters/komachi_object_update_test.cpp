#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "core/math.h"
#include "fighters/komachi.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<KomachiObject>::~CHandleManagerEx();
void Komachi::Update() { assert(false); }
void Komachi::InitializeAction() { assert(false); }
void Komachi::HandleInput() { assert(false); }
void Komachi::CpuInput() { assert(false); }
void Komachi::StoryInput() { assert(false); }
bool Komachi::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Komachi, KomachiObject> Fixture;

// Keep the active frame across ticks unless the test selects a transition.
KomachiObject& Hold(Komachi& actor, short action, int sequence, float angle = 0, float speed = 4) {
    float args[] = {angle, speed, static_cast<float>(sequence)};
    KomachiObject& object = CreateAtTestPoint<KomachiObject>(actor, action, args);
    object.duration = 1000;
    return object;
}

void TestCoin(Fixture& test) {
    KomachiObject& coin = Hold(test.actor, 800, 0);
    coin.Update();
    assert(coin.parameters[1] == 4.05f && coin.rotation.z == 2);
    assert(fabsf(coin.position.x - 95.95f) < 0.001f && coin.position.y == 60);
    coin.collision = AttackObject::kClashCanceled;
    coin.Update();
    assert(!coin.lifetime && coin.sequence_time == 1);
}

void TestDetonation(Fixture& test) {
    test.actor.spirit_trigger_time = 1;
    KomachiObject& ghost = Hold(test.actor, 855, 0);
    ghost.Update();
    assert(!ghost.lifetime && !ghost.sequence_time && test.pool.Active().size() == 3);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    CharacterObject& core = **++it;
    assert(core.action == 855 && core.sequence == 2 && core.parameters[1] == 1);
    CharacterObject& glow = **++it;
    assert(glow.action == 826 && glow.sequence == 2 && glow.parameters[1] == 0.2f);
}

void TestWave(Fixture& test) {
    KomachiObject& wave = Hold(test.actor, 852, 0);
    wave.Update();
    assert(wave.position.x == 96 && wave.position.y == 60 && wave.action_values[0] == 96);
    wave.collision = AttackObject::kHitContact;
    wave.Update();
    assert(!wave.lifetime && wave.sequence_time == 1 && test.pool.Active().size() == 10);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 8; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.action == 852 && spark.sequence == 1);
        assert(spark.parameters[0] >= 45 * i && spark.parameters[0] < 45 * i + 40);
        assert(spark.parameters[1] >= 5 && spark.parameters[1] < 5.5f);
    }
    CharacterObject& remnant = **++it;
    assert(remnant.action == 826 && !remnant.sequence && remnant.parameters[0] == wave.speed.x);
}

void TestRing(Fixture& test) {
    test.actor.action = 732;
    KomachiObject& ring = Hold(test.actor, 930, 0, 0, 1);
    ring.Update();
    assert(ring.position.x == 400 && ring.position.y == 160 && ring.channels.alpha == 20);
    ring.channels.alpha = 240;
    ring.Update();
    assert(ring.action_data[0] == 1 && ring.channels.alpha == 255);
    test.actor.action_data[4] = 1;
    ring.Update();
    assert(ring.action_data[0] == 2 && ring.sequence_time == 2);
    ring.Update();
    assert(ring.channels.alpha == 245 && ring.sequence_time == 3);
}

void TestBarrier(Fixture& test) {
    KomachiObject& core = Hold(test.actor, 861, 1);
    core.action_values[0] = 0.01f;
    core.sequence_time = 30;
    core.Update();
    assert(!core.collision_limit && !core.action_values[0] && core.scale.x == 0.99f);
    assert(test.pool.Active().size() == 3);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    KomachiObject& field = *static_cast<KomachiObject*>(*++it);
    assert(field.sequence == 2 && field.parameters[0] == 0);
    test.actor.position.x = 200;
    test.actor.movement_scale.x = 1;
    field.scale.x = 1;
    field.Update();
    assert(field.action_values[0] == 2 && test.actor.movement_scale.x == 0.1f);
    field.sequence_time = 360;
    field.Update();
    assert(field.action_data[0] == 1 && field.scale.x == 0.98f && field.channels.alpha == 250);
    core.Update();
    assert(core.channels.alpha == 245);
}

void TestCoinBurst(Fixture& test) {
    KomachiObject& coin = Hold(test.actor, 851, 1);
    coin.Update();
    assert(coin.channels.alpha == 5 && coin.position.y == 160 && coin.action_values[0] == 1);
    test.actor.sequence = 1;
    test.actor.frame = 14;
    coin.Update();
    assert(!coin.sequence && !coin.sequence_time && coin.scale.x == 6);
    assert(test.pool.Active().size() == 14);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    CharacterObject& flash = **++it;
    assert(flash.sequence == 2 && flash.parameters[1] == 0.6f);
    for (int i = 0; i < 12; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.direction == (i < 6 ? -1 : 1) && spark.sequence == 3);
        assert(spark.parameters[0] >= -45 && spark.parameters[0] < 45);
        assert(spark.parameters[1] >= 5 && spark.parameters[1] < 20);
    }
}

void TestExchange(Fixture& test) {
    test.actor.action = 604;
    KomachiObject& wisp = Hold(test.actor, 854, 0, -2, 10);
    wisp.Update();
    assert(wisp.parameters[0] == 0 && wisp.parameters[1] == 20 && wisp.layer == -1);
    assert(wisp.position.x == 390 && wisp.position.y == 112 && wisp.action_values[0] == 10);
    wisp.action_data[0] = 1;
    wisp.action_data[1] = 44;
    wisp.Update();
    assert(wisp.action_data[0] == 2 && !wisp.action_data[1] && wisp.parameters[1] == 10);
    test.actor.action_data[0] = 0;
    wisp.action_values[0] = 48;
    wisp.Update();
    assert(!wisp.lifetime && wisp.action_data[0] == 3 && test.actor.action_data[0] == 1);
    assert(wisp.position.x == 400 && wisp.position.y == 160 && wisp.sequence_time == 2);
    KomachiObject& follower = Hold(test.actor, 854, 1);
    test.actor.action = 0;
    follower.Update();
    assert(!follower.lifetime && !follower.sequence_time);
}

void TestGhostTransition(Fixture& test) {
    const int previous = g_Difficulty;
    g_Difficulty = 3;
    test.actor.action = 711;
    test.actor.action_data[0] = 1;
    KomachiObject& ghost = Hold(test.actor, 900, 0, 0, 1);
    ghost.Update();
    assert(ghost.channels.alpha == 10 && ghost.action_data[1] == 1);
    ghost.Update();
    assert(ghost.sequence == 2 && !ghost.sequence_time && ghost.collision_limit == 1);
    assert(ghost.channels.alpha == 255 && test.pool.Active().size() == 6);
    assert(test.pool.Active().back()->sequence == 4);
    ghost.sequence_time = 60;
    ghost.Update();
    assert(!ghost.collision_limit && ghost.channels.alpha == 245);
    g_Difficulty = previous;
}

void TestStoryLanding(Fixture& test) {
    KomachiObject& cue = Hold(test.actor, 999, 2, 2, -1);
    cue.position.y = 1;
    test.actor.unknown_86c[0] = 0;
    cue.Update();
    assert(test.actor.unknown_86c[0] == 1 && cue.sequence == 3 && !cue.position.y);
    assert(!cue.speed.x && !cue.speed.y && !cue.gravity.y && !cue.sequence_time);
    cue.SetSequence(4);
    test.actor.unknown_86c[1] = 1;
    cue.Update();
    assert(cue.sequence == 5 && cue.direction == 1 && !cue.sequence_time);
    cue.duration = 1;
    cue.Update();
    assert(cue.sequence == 6 && cue.speed.x == 15 && cue.speed.y == 15 && cue.gravity.y == 0.2f);
}

void TestSpiritWave(Fixture& test) {
    KomachiObject& spirit = Hold(test.actor, 801, 0);
    spirit.Update();
    assert(spirit.sequence_time == 1 && spirit.position.x == 96 && spirit.position.y == 60);
    assert(spirit.action_values[0] == 96 && spirit.scale.x == 1 && spirit.scale.y == 1);
    test.actor.action = 414;
    spirit.Update();
    assert(!spirit.lifetime && spirit.sequence_time == 1 && test.pool.Active().size() == 10);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 8; ++i) {
        CharacterObject& shard = **++it;
        assert(shard.action == 801 && shard.sequence == 1 && shard.parameters[0] >= i * 45);
        assert(shard.parameters[0] < i * 45 + 40 && shard.parameters[1] >= 5);
    }
    CharacterObject& trail = **++it;
    assert(trail.action == 826 && trail.sequence == 4 && trail.parameters[0] == spirit.speed.x);
    assert(trail.parameters[1] == spirit.speed.y);
}

void TestRisingWisps(Fixture& test) {
    const float angles[] = {-70, -110, -50, -130};
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[0] = static_cast<char>(level);
        KomachiObject& wisp = Hold(test.actor, 810, 0);
        wisp.sequence_time = 1;
        wisp.Update();
        const int count = level < 3 ? 1 : level == 3 ? 2 : 4;
        assert(!wisp.lifetime && wisp.sequence_time == 1);
        assert(test.pool.Active().size() == static_cast<size_t>(count + 1));
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        for (int i = 0; i < count; ++i) {
            CharacterObject& child = **++it;
            assert(child.action == 810 && child.sequence == (level < 3 ? 1 : 4));
            assert(child.parameters[0] == (level < 3 ? -90 : angles[i]));
            assert(!child.parameters[1] && child.direction == -1);
        }
        test.pool.ClearObjects();
    }
}

void TestWispTransitions(Fixture& test) {
    for (int sequence = 0; sequence <= 4; ++sequence) {
        KomachiObject& edge = Hold(test.actor, 811, sequence);
        edge.duration = 1;
        edge.Update();
        assert(edge.sequence == sequence + 1 && !edge.lifetime);
        assert(!edge.sequence_time && !edge.frame_time);
    }
}

void TestGroundWisp(Fixture& test) {
    KomachiObject& wisp = Hold(test.actor, 812, 0);
    wisp.sequence_time = 1;
    wisp.Update();
    assert(wisp.position.x == 96 && !wisp.position.y && test.pool.Active().size() == 1);
    wisp.position.y = 1;
    wisp.Update();
    assert(!wisp.lifetime && wisp.sequence_time == 2 && test.pool.Active().size() == 9);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 8; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.action == 812 && spark.sequence == 1);
        assert(spark.parameters[0] >= i * 45 && spark.parameters[0] < i * 45 + 40);
        assert(spark.parameters[1] >= 15 && spark.parameters[1] < 16.5f);
    }
}

void TestFallingSpirit(Fixture& test) {
    KomachiObject& spirit = Hold(test.actor, 815, 3);
    spirit.speed.y = 0.5f;
    spirit.Update();
    assert(!spirit.sequence && !spirit.sequence_time && !spirit.speed.y);
    assert(spirit.position.x == 100 && spirit.position.y == 60);
    spirit.duration = 1000;
    spirit.speed.y = -4;
    spirit.Update();
    assert(spirit.speed.y == -4 && spirit.position.y == 56 && spirit.position.x == 96);
    spirit.sequence_time = 120;
    spirit.Update();
    assert(!spirit.lifetime && spirit.sequence_time == 120 && test.pool.Active().size() == 10);
    CharacterObject& trail = *test.pool.Active().back();
    assert(trail.action == 826 && !trail.sequence && trail.parameters[1] == -4);
}

void TestSparkAndRing(Fixture& test) {
    KomachiObject& spark = Hold(test.actor, 817, 0);
    spark.channels.alpha = 10;
    spark.rotation.z = 90;
    spark.Update();
    assert(!spark.channels.alpha && spark.lifetime && spark.rotation.z == 56);
    assert(spark.parameters[1] == 3.4f && fabsf(spark.position.x - 96.6f) < 0.001f);
    spark.Update();
    assert(!spark.lifetime && spark.sequence_time == 1);

    KomachiObject& ring = Hold(test.actor, 820, 1);
    ring.scale.x = ring.scale.y = 1;
    ring.Update();
    assert(ring.scale.x == 1.2f && ring.scale.y == 1.2f);
    ring.frame = 1;
    ring.channels.alpha = 10;
    ring.Update();
    assert(ring.lifetime && !ring.channels.alpha && ring.sequence_time == 2);
    assert(fabsf(ring.scale.x - 1.22f) < 0.001f && fabsf(ring.scale.y - 1.14f) < 0.001f);

    KomachiObject& flash = Hold(test.actor, 820, 2);
    flash.channels.alpha = 10;
    flash.Update();
    assert(!flash.lifetime && !flash.sequence_time && flash.channels.alpha == 10);
}

void TestBarrierSeed(Fixture& test) {
    KomachiObject& seed = Hold(test.actor, 821, 0, 40);
    seed.sequence_time = 24;
    seed.Update();
    assert(test.pool.Active().size() == 1 && seed.channels.alpha == 255);
    seed.Update();
    assert(test.pool.Active().size() == 10 && seed.channels.alpha == 245);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    KomachiObject& core = *static_cast<KomachiObject*>(*++it);
    assert(core.action == 821 && core.sequence == 1 && core.parameters[0] == 40);
    for (int i = 0; i < 8; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.action == 817 && spark.sequence == 2 && spark.parameters[1] == 10);
        assert(spark.parameters[0] >= 60 * i + 30 && spark.parameters[0] < 60 * i + 60);
        assert(spark.layer == (i < 3 ? 1 : -1));
    }
    core.action_values[0] = 0.01f;
    core.sequence_time = 4;
    core.Update();
    assert(!core.collision_limit && !core.action_values[0] && test.pool.Active().size() == 12);
    assert(test.pool.Active().back()->sequence == 3 && test.pool.Active().back()->parameters[0] == 40);
}

void TestRisingOrbit(Fixture& test) {
    KomachiObject& spirit = Hold(test.actor, 822, 0, 90, 20);
    spirit.action_values[0] = -90;
    spirit.action_values[1] = 1;
    spirit.action_values[2] = 2;
    spirit.Update();
    assert(spirit.layer == -1 && !spirit.parameters[0] && spirit.parameters[1] == 19);
    assert(spirit.position.x == 331 && spirit.position.y == 63 && spirit.channels.alpha == 10);
    spirit.channels.alpha = 250;
    spirit.Update();
    assert(spirit.layer == 1 && spirit.channels.alpha == 255 && spirit.action_data[0] == 1);
    spirit.Update();
    assert(spirit.channels.alpha == 248);
}

void TestTrailRelease(Fixture& test) {
    KomachiObject& spirit = Hold(test.actor, 825, 0);
    test.actor.action = 564;
    spirit.Update();
    assert(!spirit.lifetime && !spirit.sequence_time && test.pool.Active().size() == 10);
    assert(spirit.position.x == 96 && spirit.position.y == 60);
    CharacterObject& remnant = *test.pool.Active().back();
    assert(remnant.action == 826 && !remnant.sequence && remnant.parameters[0] == 4);
    test.actor.action = 412;
    remnant.Update();
    assert(!remnant.lifetime && !remnant.sequence_time && test.pool.Active().size() == 11);
    assert(test.pool.Active().back()->action == 826 && test.pool.Active().back()->sequence == 3);
}

void TestDriftSpirit(Fixture& test) {
    for (int sequence = 0; sequence <= 4; sequence += 4) {
        KomachiObject& spirit = Hold(test.actor, 826, sequence, 2, 6);
        spirit.speed.y = -1;
        spirit.sequence_time = sequence == 0 ? 89 : 179;
        spirit.channels.alpha = 10;
        spirit.Update();
        assert(spirit.channels.alpha == 10 && fabsf(spirit.position.x - 98.1f) < 0.001f);
        assert(fabsf(spirit.position.y - 64.7f) < 0.001f);
        spirit.Update();
        assert(spirit.lifetime && !spirit.channels.alpha);
        spirit.Update();
        assert(!spirit.lifetime && spirit.sequence_time == (sequence == 0 ? 91 : 181));
    }
}

void TestTimedField(Fixture& test) {
    for (int level = 1; level <= 3; ++level) {
        test.actor.skill_levels[7] = static_cast<char>(level);
        test.actor.spirit_trigger_time = 1;
        KomachiObject& spirit = Hold(test.actor, 827, 0);
        spirit.Update();
        assert(!spirit.lifetime && test.pool.Active().size() == 3);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        KomachiObject& field = *static_cast<KomachiObject*>(*++it);
        assert(field.action == 827 && field.sequence == (level == 1 ? 2 : 3));
        assert(test.pool.Active().back()->action == 826 && test.pool.Active().back()->sequence == 2);
        field.duration = 1000;
        field.sequence_time = (level == 1 ? 15 : level == 2 ? 25 : 40) - 1;
        field.Update();
        assert(field.collision_limit == 1 && field.channels.alpha == 255);
        field.Update();
        assert(!field.collision_limit && field.channels.alpha == 245);
        test.pool.ClearObjects();
    }
}

void TestHealingSpirit(Fixture& test) {
    const short spells[] = {830, 857};
    const short health[] = {0, 900, 990};
    test.actor.max_hp = 1000;
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 3; ++j) {
            KomachiObject& spirit = Hold(test.actor, spells[i], 1);
            test.actor.hp = health[j];
            spirit.position.x = test.actor.position.x;
            spirit.Update();
            assert(!spirit.lifetime && !spirit.sequence_time && test.pool.Active().size() == 7);
            assert(test.actor.hp == (j == 0 ? 0 : j == 2 ? 1000 : i == 0 ? 915 : 925));
            std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
            for (int n = 0; n < 6; ++n) {
                CharacterObject& spark = **++it;
                assert(spark.action == spells[i] && spark.sequence == 3);
                assert(spark.parameters[0] >= 0 && spark.parameters[0] < 360);
                assert(spark.parameters[1] >= 4 && spark.parameters[1] < 12);
            }
            test.pool.ClearObjects();
        }
    }
}

void TestFallingSpark(Fixture& test) {
    KomachiObject& spark = Hold(test.actor, 850, 1);
    spark.scale.x = spark.scale.y = 1;
    spark.sequence_time = 29;
    spark.Update();
    assert(spark.channels.alpha == 255 && spark.scale.y == 1.5f && spark.position.x == 96);
    assert(fabsf(spark.position.y - 59.7f) < 0.001f);
    spark.Update();
    assert(spark.channels.alpha == 240 && spark.action_values[0] == 0.05f);
}

void TestOscillatingWave(Fixture& test) {
    KomachiObject& wave = Hold(test.actor, 853, 0, 2, 5);
    wave.sequence_time = 30;
    wave.Update();
    assert(wave.speed.x == 2.1f && wave.speed.y == 5);
    assert(fabsf(wave.position.x - 97.9f) < 0.001f && wave.position.y == 65);
    assert(test.pool.Active().size() == 2);
    CharacterObject& spark = *test.pool.Active().back();
    assert(spark.action == 853 && spark.sequence == 1 && spark.layer == -1);
    wave.position.x = -201;
    wave.Update();
    assert(!wave.lifetime && wave.sequence_time == 31 && wave.position.x == -201);
}

void TestDropletTrail(Fixture& test) {
    KomachiObject& drop = Hold(test.actor, 856, 0, 7, -15);
    drop.Update();
    assert(drop.position.y == 45 && test.pool.Active().size() == 3);
    CharacterObject& halo = *test.pool.Active().back();
    assert(halo.action == 856 && halo.sequence == 4 && halo.parameters[0] == 7);
    drop.Update();
    assert(drop.position.y == 30 && test.pool.Active().size() == 4);
    assert(test.pool.Active().back()->sequence == 1);
}

void TestStoryBarrier(Fixture& test) {
    test.actor.action = 720;
    test.actor.movement_scale.x = 1;
    test.actor.position.x = 300;
    KomachiObject& edge = Hold(test.actor, 901, 2);
    edge.Update();
    assert(edge.scale.x == 2 && test.actor.movement_scale.x == 0.1f);
    test.actor.movement_scale.x = 1;
    test.actor.position.x = 301;
    edge.Update();
    assert(test.actor.movement_scale.x == 1);
    test.actor.action = 0;
    edge.Update();
    assert(edge.action_data[0] == 1 && edge.channels.alpha == 250 && edge.scale.x == 1.96f);
}

void TestStoryShot(Fixture& test) {
    const int duration[] = {240, 300, 480, 480};
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        KomachiObject& shot = Hold(test.actor, 902, 0);
        assert(shot.action_data[0] == duration[difficulty] && test.pool.Active().size() == 3);
        shot.sequence_time = duration[difficulty] - 1;
        shot.Update();
        assert(shot.position.x == 96 && shot.lifetime);
        shot.Update();
        assert(!shot.lifetime && test.pool.Active().size() == 7);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        ++it;
        assert((*it)->sequence == 2);
        ++it;
        assert((*it)->sequence == 3);
        for (int i = 0; i < 4; ++i) {
            CharacterObject& fragment = **++it;
            assert(fragment.action == 902 && fragment.sequence == 1);
            assert(fragment.parameters[0] >= i * 90 && fragment.parameters[0] < i * 90 + 40);
            assert(fragment.parameters[1] >= 15 && fragment.parameters[1] < 16.5f);
        }
        test.pool.ClearObjects();
    }
    g_Difficulty = 0;
}

void TestCommonParticles(Fixture& test) {
    KomachiObject& emitter = Hold(test.actor, 980, 0, 0, 2);
    emitter.Update();
    assert(test.pool.Active().size() == 2);
    CharacterObject& particle = *test.pool.Active().back();
    assert(particle.sequence == 1 && particle.parameters[0] == emitter.action_values[0]);
    particle.Update();
    assert(particle.channels.alpha == 5 && particle.speed.y == 1.01f);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3 && test.pool.Active().size() == 2);
}

void TestSpellAnchor(Fixture& test) {
    test.actor.action = 600;
    test.actor.sequence = 1;
    KomachiObject& anchor = Hold(test.actor, 990, 0);
    anchor.Update();
    assert(anchor.position.x == 482 && anchor.position.y == 192 && anchor.sequence_time == 1);
    test.actor.sequence = 2;
    anchor.direction = 1;
    anchor.Update();
    assert(!anchor.lifetime && anchor.position.x == 318 && anchor.sequence_time == 1);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kKomachi, 16);
    test.actor.action = 0;
    test.actor.sequence = test.actor.frame = 0;
    test.actor.direction = 1;
    test.actor.hp = 1000;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.spirit_trigger_time = 0;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestCoin);
    Run(TestDetonation);
    Run(TestWave);
    Run(TestRing);
    Run(TestBarrier);
    Run(TestCoinBurst);
    Run(TestExchange);
    Run(TestGhostTransition);
    Run(TestStoryLanding);
    Run(TestSpiritWave);
    Run(TestRisingWisps);
    Run(TestWispTransitions);
    Run(TestGroundWisp);
    Run(TestFallingSpirit);
    Run(TestSparkAndRing);
    Run(TestBarrierSeed);
    Run(TestRisingOrbit);
    Run(TestTrailRelease);
    Run(TestDriftSpirit);
    Run(TestTimedField);
    Run(TestHealingSpirit);
    Run(TestFallingSpark);
    Run(TestOscillatingWave);
    Run(TestDropletTrail);
    Run(TestStoryBarrier);
    Run(TestStoryShot);
    Run(TestCommonParticles);
    Run(TestSpellAnchor);
    return 0;
}
