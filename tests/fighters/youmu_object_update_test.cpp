#include "object_setup_fixture.h"
#include "../battle/manager_stub.h"
#include "fighters/youmu.h"

#include <iterator>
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

class Effects : public IEffectManager {
public:
    Effects() : count(0) {}
    virtual void Load(const char*, unsigned int) { assert(false); }
    virtual void Clear() { assert(false); }
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        assert(id == 7 && x == 100 && y == 60 && direction == 1 && layer == 1);
        assert(owner == impact.attacker);
        ++count;
        return 0;
    }
    virtual void ClearObjects() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Draw(char) { assert(false); }
    virtual void Reserved() { assert(false); }
    virtual void Detach(AnimationObject*) {}
    int count;
};

class Target : public Youmu {
public:
    explicit Target(PlayerInfo* player) : Youmu(player) {}
    virtual void SetAction(short id) { action = id; }
};

} // namespace

void CBattleManagerBase::ApplyDamage(AttackObject* attacker, Character* target, int base_damage,
                                     int rate, short hits, bool scale) {
    assert(this == g_BattleManager && impact.attacker == attacker && impact.target == target);
    assert(rate == 900 && hits == 1 && scale);
    impact.base_damage = base_damage;
    ++impact.hits;
}

template CHandleManagerEx<YoumuObject>::~CHandleManagerEx();
void Youmu::Update() { assert(false); }
void Youmu::InitializeAction() { assert(false); }
void Youmu::HandleInput() { assert(false); }
void Youmu::CpuInput() { assert(false); }
void Youmu::StoryInput() { assert(false); }
bool Youmu::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Youmu, YoumuObject> Fixture;

YoumuObject& Spawn(Youmu& actor, short action, int sequence,
                   float angle = 0, float speed = 0, float delay = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), delay, 0};
    return CreateAtTestPoint<YoumuObject>(actor, action, args, 1);
}

// Shots, auras and skill effects

void TestVolley(Fixture& test) {
    Youmu& actor = test.actor;
    actor.action = 0;
    actor.sounds[0] = 14;
    actor.position.x = 400;
    actor.position.y = 60;
    actor.direction = 1;
    YoumuObject& source = Spawn(actor, 800, 0, 0, 4, 2);
    source.duration = 1000;
    source.Update();
    assert(played_sound == 14 && source.position.x == 104);
    assert(source.action_data[0] == 1 && test.pool.Active().size() == 3);
    CharacterObject* flash = test.pool.Active().back();
    assert(flash->sequence == 3 && flash->position.x == source.position.x);
    std::list<CharacterObject*>::const_iterator child = test.pool.Active().begin();
    CharacterObject* charge = *++child;
    assert(charge->sequence == 2 && charge->position.x == flash->position.x);
    source.Update();
    assert(source.lifetime && test.pool.Active().size() == 3);
    source.Update();
    assert(!source.lifetime && source.action_data[0] == 2);
    assert(test.pool.Active().size() == 5 && test.pool.Active().back()->position.x == 112);

    charge->duration = 1000;
    charge->sequence_time = 17;
    charge->Update();
    assert(test.pool.Active().size() == 5 && charge->channels.alpha == 255);
    charge->Update();
    assert(test.pool.Active().size() == 6 && charge->channels.alpha == 240);
    CharacterObject* shot = test.pool.Active().back();
    assert(shot->action == 800 && shot->sequence == 1 && shot->parameters[1] == 5);
    assert(shot->position.x == 104 && shot->collision_limit == 1);
    test.pool.ClearObjects();

    // The timed variant creates its flash in the child's initializer.
    YoumuObject& pulse = Spawn(actor, 801, 1, 0, 0, 14);
    pulse.duration = 1000;
    pulse.Update();
    assert(test.pool.Active().size() == 3 && pulse.channels.alpha == 240);
    child = test.pool.Active().begin();
    shot = *++child;
    assert(test.pool.Active().back()->sequence == 2);
    assert(shot->action == 801 && shot->sequence == 0 && shot->parameters[3] == 14);
    shot->duration = 1000;
    shot->sequence_time = 13;
    shot->Update();
    assert(shot->collision_limit == 1 && shot->parameters[1] == 6.5f);
    shot->Update();
    assert(!shot->collision_limit && shot->parameters[1] == 7);
    test.pool.ClearObjects();
}

void TestAura(Fixture& test) {
    Youmu& actor = test.actor;
    actor.direction = -1;
    actor.sequence = 0;
    actor.position.x = 400;
    actor.position.y = 60;
    actor.speed.x = 3;
    actor.speed.y = 4;
    for (short id = 811; id <= 812; ++id) {
        actor.action = id == 811 ? 520 : 540;
        YoumuObject& aura = Spawn(actor, id, 0);
        aura.duration = 1000;
        aura.Update();
        // These two add the fighter's speed in the object's facing direction.
        assert(aura.position.x == 403 && aura.position.y == 64 && aura.direction == 1);
        assert(aura.skill_index == id - 810 && aura.lifetime);
        actor.action = 0;
        aura.Update();
        assert(!aura.lifetime);
    }
    actor.action = 565;
    YoumuObject& blade = Spawn(actor, 821, 0);
    blade.duration = 1000;
    blade.speed.x = 1;
    blade.speed.y = 2;
    blade.Update();
    assert(blade.direction == -1 && blade.position.x == 249 && blade.position.y == 177);
    actor.action = 302;
    blade.Update();
    assert(!blade.lifetime);
    YoumuObject& follow = Spawn(actor, 848, 0);
    follow.duration = 1000;
    follow.Update();
    assert(follow.position.x == 400 && follow.position.y == 60 && follow.frame_time == 1);
    actor.hit_stop = 1;
    follow.Update();
    assert(follow.frame_time == 1 && follow.lifetime);
    actor.action = 304;
    YoumuObject& frozen = Spawn(actor, 848, 1);
    frozen.Update();
    assert(!frozen.lifetime && frozen.frame_time == 0);
    actor.hit_stop = 0;
    actor.direction = 1;
    test.pool.ClearObjects();
}

void TestArcFade(Fixture& test) {
    for (int sequence = 5; sequence <= 6; ++sequence) {
        YoumuObject& arc = Spawn(test.actor, 810, sequence);
        const int lifetime = arc.lifetime;
        int step = sequence == 5 ? 10 : 15;
        arc.duration = 1000;
        arc.speed.x = 0;
        arc.channels.alpha = static_cast<unsigned char>(step);
        arc.channels.red = 100;
        arc.channels.green = 60;
        arc.channels.blue = 200;
        arc.Update();
        assert(arc.skill_index == 0 && arc.speed.x == 0.1f);
        assert(arc.channels.alpha == 0 && arc.channels.blue == 200);
        assert(arc.channels.red == 100 - step && arc.channels.green == 60 - step);
        assert(arc.lifetime == lifetime && arc.sequence_time == 1);
        arc.Update();
        assert(arc.lifetime == lifetime - 1 && arc.sequence_time == 1);
        test.pool.ClearObjects();
    }
}

void TestWaves(Fixture& test) {
    Youmu& actor = test.actor;
    actor.skill_levels[4] = 4;
    for (int start = 0; start <= 3; start += 3) {
        YoumuObject& wave = Spawn(actor, 815, start, 2, 1, 2);
        wave.sequence_time = 1;
        wave.duration = 1000;
        wave.Update();
        assert(wave.collision_limit == (start ? 2 : 1));
        assert(wave.position.x == 105 && wave.position.y == 61);
        wave.Update();
        assert(wave.sequence == start + 2 && wave.sequence_time == 0);
        assert(wave.position.x == 105 && !wave.collision_limit);
        wave.Update();
        assert(wave.speed.x > 4.79f && wave.speed.x < 4.81f);
    }
    YoumuObject& disc = Spawn(actor, 820, 2);
    disc.duration = 1000;
    disc.speed.x = 4;
    disc.speed.y = 2;
    disc.Update();
    assert(disc.scale.x == 1.05f && disc.scale.y == disc.scale.x);
    assert(disc.position.x == 104 && disc.position.y == 62);
    test.pool.ClearObjects();
}

void TestDashTrail(Fixture& test) {
    Youmu& player = test.actor;
    player.action = 545;
    player.sequence = 0;
    player.frame = 6;
    player.position.x = 300;
    player.position.y = 70;
    player.speed.x = 10;
    YoumuObject& trail = Spawn(player, 817, 1);
    trail.duration = 1000;
    trail.direction = 1;
    trail.channels.alpha = 80;
    const int lifetime = trail.lifetime;
    trail.Update();
    assert(!trail.action_data[0] && trail.position.x == 300 && trail.position.y == 70);
    player.position.x = 400;
    player.frame = 7;
    trail.Update();
    assert(trail.action_data[0] == 1 && trail.position.x == 400 && trail.speed.x == 10);
    player.position.x = 500;
    trail.Update();
    assert(trail.position.x == 409.8f && trail.speed.x == 9.8f && trail.channels.alpha == 70);
    player.action = 0;
    trail.Update();
    assert(trail.sequence_time == 3 && trail.lifetime == lifetime - 1);
    test.pool.ClearObjects();
}

void TestShockwave(Fixture& test) {
    YoumuObject& wave = Spawn(test.actor, 818, 0, 0, 0.1f);
    wave.duration = 1000;
    wave.channels.alpha = 73;
    wave.Update();
    assert(wave.channels.alpha == 65 && wave.collision_limit == 1);
    assert(wave.scale.x == 0.6f && wave.scale.y == wave.scale.x && wave.parameters[1] == 0.02f);
    wave.Update();
    assert(wave.channels.alpha == 57 && !wave.collision_limit);
    test.pool.ClearObjects();
}

void TestVerticalTrail(Fixture& test) {
    Youmu& player = test.actor;
    player.action = 551;
    player.sequence = 10;
    player.direction = -1;
    player.speed.y = 4;
    player.hit_stop = 1;
    YoumuObject& trail = Spawn(player, 822, 2);
    trail.duration = 1000;
    const int lifetime = trail.lifetime;
    trail.Update();
    assert(trail.direction == -1 && trail.position.y == player.position.y);
    player.hit_stop = 0;
    trail.Update();
    assert(trail.position.y == player.position.y + 4 && trail.position.x == player.position.x);
    player.sequence = 8;
    trail.Update();
    assert(trail.lifetime == lifetime - 1 && trail.sequence_time == 2);
    test.pool.ClearObjects();
}

void TestTrails(Fixture& test) {
    Youmu& actor = test.actor;
    YoumuObject& fleck = Spawn(actor, 813, 1);
    fleck.duration = 1000;
    fleck.channels.alpha = 20;
    const float initial = fleck.rotation.z;
    fleck.Update();
    assert(fleck.rotation.z == initial + 15 && fleck.lifetime && fleck.channels.alpha == 0);
    fleck.Update();
    assert(!fleck.lifetime && fleck.sequence_time == 1);

    YoumuObject& ring = Spawn(actor, 823, 1);
    ring.sequence_time = 2;
    ring.duration = 1000;
    ring.action_values[0] = 0.01f;
    ring.Update();
    assert(ring.action_values[0] == 0.02f && ring.scale.x == 1.02f);
    assert(ring.channels.alpha == 240 && ring.channels.red == 240);
    assert(ring.channels.green == 240 && ring.channels.blue == 255);

    YoumuObject& trace = Spawn(actor, 862, 2, 0, 10);
    trace.duration = 1000;
    trace.action_values[0] = 4;
    trace.Update();
    assert(trace.rotation.z == 3.96f && trace.parameters[1] == 9.8f);
    assert(trace.channels.alpha == 250 && trace.position.x > 109 && trace.position.y > 60);

    YoumuObject& canceled = Spawn(actor, 850, 0);
    canceled.collision = AttackObject::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && !canceled.sequence_time);

    YoumuObject& slash = Spawn(actor, 853, 1);
    slash.duration = 1000;
    slash.Update();
    assert(slash.position.x == 200 && slash.position.y == 60);
    slash.scale.y = 0.1f;
    slash.Update();
    assert(!slash.lifetime && slash.position.x == 200);
    test.pool.ClearObjects();
}

// Spell effects

void TestSpellArc(Fixture& test) {
    Youmu& player = test.actor;
    for (short action = 851; action <= 854; action += 3) {
        YoumuObject& arc = Spawn(player, action, 0);
        const int lifetime = arc.lifetime;
        player.action = action - 250;
        player.direction = 1;
        arc.direction = -1;
        arc.duration = 1000;
        player.position.x = 50;
        player.position.y = 20;
        player.speed.x = 4.5f;
        player.speed.y = -7;
        player.hit_stop = 1;
        arc.Update();
        // The arc predicts the next position even when its animation is held.
        assert(arc.position.x == 45.5f && arc.position.y == 13);
        assert(!arc.sequence_time && arc.lifetime == lifetime);
        player.hit_stop = 0;
        player.speed.x = -3;
        player.position.y = 40;
        arc.Update();
        assert(arc.position.x == 53 && arc.position.y == 33);
        assert(arc.sequence_time == 1 && arc.lifetime == lifetime);
        player.action = 0;
        arc.Update();
        assert(arc.lifetime == lifetime - 1 && arc.sequence_time == 1);
        test.pool.ClearObjects();
    }
}

void TestSpin(Fixture& test) {
    for (short action = 852; action <= 855; action += 3) {
        YoumuObject& flash = Spawn(test.actor, action, 1, 20);
        flash.duration = 1000;
        flash.scale.x = 2;
        flash.action_values[0] = 10;
        flash.action_values[1] = 0.5f;
        flash.channels.alpha = 10;
        const int lifetime = flash.lifetime;
        flash.Update();
        assert(flash.rotation.z == 30 && flash.action_values[0] == 9.8f);
        assert(flash.scale.x == 2.5f && flash.scale.y == 2.5f);
        assert(flash.channels.alpha == 5 && flash.lifetime == lifetime);
        flash.action_values[0] = -3;
        flash.Update();
        assert(flash.rotation.z == 27 && flash.action_values[0] == 0.1f);
        assert(flash.channels.alpha == 5 && flash.lifetime == lifetime - 1);
        assert(flash.sequence_time == 1);
        test.pool.ClearObjects();
    }
}

void TestStream(Fixture& test) {
    Youmu& actor = test.actor;
    actor.action = 607;
    actor.frame = 9;
    actor.position.x = 400;
    actor.position.y = 60;
    YoumuObject& stream = Spawn(actor, 857, 0);
    stream.duration = 1000;
    stream.Update();
    assert(stream.action_data[0] == 1 && stream.position.x == 450);
    assert(test.pool.Active().size() == 3 && test.pool.Active().back()->sequence == 4);
    assert(stream.collision_limit && stream.sequence == 0);
    actor.frame = 10;
    stream.Update();
    assert(stream.sequence == 2 && !stream.collision_limit && test.pool.Active().size() == 4);
    stream.Update();
    assert(stream.action_data[0] == 3 && test.pool.Active().size() == 4);
    test.pool.ClearObjects();

    YoumuObject& emitter = Spawn(actor, 980, 0, 0, 2);
    emitter.duration = 1000;
    emitter.Update();
    assert(test.pool.Active().size() == 2);
    CharacterObject* particle = test.pool.Active().back();
    assert(particle->sequence == 1 && particle->channels.alpha == 0);
    particle->Update();
    assert(particle->channels.alpha == 5 && particle->position.y > 61);
    emitter.Update();
    assert(emitter.lifetime && emitter.sequence_time == 2);
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3 && test.pool.Active().size() == 2);
    test.pool.ClearObjects();
}

void TestOrbitImpact(Fixture& test) {
    Battle battle;
    Effects effects;
    ObjectPlayer player(kYoumu);
    player.player_index = 1;
    Target target(&player);
    Youmu& actor = test.actor;
    actor.action = 608;
    actor.opponent = &target;
    g_BattleManager = &battle;
    g_EffectManager = &effects;
    for (int pass = 0; pass < 3; ++pass) {
        actor.weather = pass == 0 ? Character::kNoWeather : Character::kShortenOnCardUse;
        actor.weather_immunity = pass == 2 ? 10 : 0;
        target.action = Character::kIdle;
        target.knockback.x = target.knockback.y = 4;
        target.hit_stop = 0;
        YoumuObject& orb = Spawn(actor, 858, 3, 0, 4, 1);
        orb.duration = 1000;
        orb.action_values[2] = 5;
        impact.attacker = &orb;
        impact.target = &target;
        impact.hits = 0;
        orb.Update();
        assert(orb.parameters[1] == -1 && orb.action_data[4] == 1);
        assert(impact.hits == 1 && impact.base_damage == (pass == 1 ? 1875 : 1500));
        assert(target.action == 72 && target.hit_stop == 60);
        assert(target.knockback.x == 0 && target.knockback.y == 0);
        assert(test.pool.Active().size() == 9 && effects.count == pass + 1);

        // A negative radius persists for more than one frame.
        orb.Update();
        assert(impact.hits == 1 && test.pool.Active().size() == 9);
        test.pool.ClearObjects();
    }
    g_EffectManager = 0;
    g_BattleManager = 0;
    actor.opponent = &actor;
}

// Companion commands and the delayed pose queue

void TestCompanion(Fixture& test) {
    Youmu& actor = test.actor;
    actor.position.x = 400;
    actor.position.y = 60;
    actor.direction = 1;
    actor.action = 0;
    actor.hp = 1000;
    actor.companion_command = 1;
    actor.companion_delay = 0;
    YoumuObject& partner = Spawn(actor, 899, 0);
    partner.Update();
    assert(partner.sequence == 2 && partner.action_data[0] == 0);
    assert(partner.position.x == 100 && partner.position.y == 60);
    assert(partner.speed.x == 5 && partner.speed.y == 5);
    assert(!actor.companion_command && !actor.companion_busy);
    test.pool.ClearObjects();
}

void TestCommands(Fixture& test) {
    Youmu& actor = test.actor;
    actor.sounds[0] = 10;
    actor.sounds[1] = 11;
    actor.sounds[2] = 12;
    actor.action = 0;
    actor.companion_command = 1;
    YoumuObject& partner = Spawn(actor, 899, 0);
    partner.Update();
    assert(played_sound == 11 && partner.sequence == 2);
    partner.sequence_time = 10;
    partner.duration = 1000;
    partner.Update();
    assert(played_sound == 10 && actor.companion_busy);
    assert(partner.action_data[0] == 1 && test.pool.Active().size() == 3);
    CharacterObject* shot = test.pool.Active().back();
    assert(shot->action == 801 && shot->sequence == 1);
    assert(shot->parameters[0] == 180 && shot->parameters[3] == 15);
    partner.action_data[0] = 11;
    partner.sequence_time = 90;
    partner.Update();
    assert(partner.sequence == 0 && !actor.companion_busy);

    actor.companion_command = 2;
    partner.Update();
    assert(partner.sequence == 3 && partner.parameters[0] == -10);
    assert(partner.parameters[1] == 40 && partner.collision_limit == 1);
    assert(!actor.companion_command && played_sound == 12);
    partner.sequence_time = 14;
    partner.Update();
    assert(!partner.sequence && !partner.collision_limit && partner.layer == -1);
    assert(!partner.speed.x && !partner.speed.y);

    actor.skill_levels[3] = 3;
    actor.companion_command = 4;
    partner.Update();
    assert(partner.sequence == 8 && partner.skill_index == 3 && partner.parameters[1] == 30);
    partner.collision = AttackObject::kHitContact;
    partner.sequence_time = 14;
    partner.duration = 1000;
    partner.Update();
    assert(actor.companion_delay == 270 && partner.parameters[1] == 26);
    for (int i = 0; i < 7; ++i)
        partner.Update();
    assert(partner.sequence == 0 && partner.layer == -1 && !actor.companion_busy);
    test.pool.ClearObjects();
}

void TestEcho(Fixture& test) {
    Youmu& actor = test.actor;
    actor.action = 602;
    actor.companion_command = 3;
    actor.companion_delay = 0;
    actor.echo_time = 0;
    YoumuObject& partner = Spawn(actor, 899, 0);
    partner.Update();
    assert(partner.sequence == 6 && partner.ignore_time_stop && !actor.companion_command);
    actor.echo_time = 240;
    partner.Update();
    assert(partner.sequence == 7 && partner.channels.alpha == 128 && partner.layer == -1);
    Youmu::Pose pose = {};
    pose.frame = partner.attack_frame;
    pose.direction = -1;
    pose.collision_limit = 3;
    pose.position.x = 250;
    actor.poses.push_front(pose);
    for (int i = 0; i < 10; ++i) {
        pose.position.x = static_cast<float>(i);
        actor.poses.push_front(pose);
    }
    actor.time_stop = 1;
    partner.Tick();
    assert(partner.render_mode == kGrayscale && actor.companion_busy);
    assert(partner.position.x == 250 && partner.collision_limit == 3);
    actor.echo_time = 0;
    partner.Tick();
    assert(!partner.ignore_time_stop && !actor.companion_busy && partner.render_mode == kNormal);
    assert(partner.sequence == 0 && partner.channels.alpha == 255);
    actor.time_stop = 0;
    actor.action = 0;
    actor.poses.clear();
    test.pool.ClearObjects();
}

void TestChargeTrail(Fixture& test) {
    Youmu& actor = test.actor;
    actor.action = 0;
    actor.skill_levels[3] = 2;
    for (short command = 0; command <= 1; ++command) {
        YoumuObject& partner = Spawn(actor, 899, 8, 0, 30);
        partner.duration = 1000;
        partner.action_data[0] = command;
        partner.hp = -50;
        partner.Update();
        // Reinforced charges can still emit both trail variants on even ticks.
        assert(partner.parameters[1] == (command ? 30 : 26));
        assert(test.pool.Active().size() == (command ? 3 : 1));
        if (command) {
            CharacterObject* trail = test.pool.Active().back();
            assert(trail->action == 813 && trail->sequence == 0);
        }
        partner.Update();
        assert(test.pool.Active().size() == (command ? 4 : 1));
        assert(partner.parameters[1] == (command ? 30 : 22));
        test.pool.ClearObjects();
    }
}

// Story effects and entrance

void TestBeam(Fixture& test) {
    Youmu& actor = test.actor;
    actor.action = 710;
    actor.action_data[0] = 1;
    actor.sounds[50] = 42;
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        YoumuObject& beam = Spawn(actor, 900, 0, 13.5f);
        beam.duration = 1000;
        beam.scale.x = 1;
        beam.scale.y = 1;
        beam.Update();
        assert(beam.action_data[0] == 1 && beam.action_data[2] == 1);
        assert(beam.extra_box && beam.extra_box->angle == 13);
        const Box& box = beam.extra_box->box;
        assert(box.x1 == 0 && box.x2 == 333 && box.y1 == -10 && box.y2 == 10);
        const size_t count = level == 0 ? 4 : level == 1 ? 15 : 23;
        assert(test.pool.Active().size() == count);
        beam.Update();
        assert(test.pool.Active().size() == count);
        beam.sequence_time = 90;
        beam.Update();
        assert(beam.action_data[0] == 2 && beam.sequence_time == 90);
        beam.Update();
        assert(beam.channels.alpha == 240 && beam.collision_limit == 0);
        test.pool.ClearObjects();
    }
    actor.action_data[0] = 0;
    actor.action = 0;
}

void TestFadeEndpoints(Fixture& test) {
    static const struct {
        short action;
        int sequence;
        int step;
        int threshold;
    } cases[] = {
        {900, 0, 15, 15}, {930, 0, 15, 15}, {930, 1, 15, 15},
        {930, 7, 15, 15}, {855, 1, 5, 6}, {900, 5, 5, 6}
    };
    for (unsigned int i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        YoumuObject& effect = Spawn(test.actor, cases[i].action, cases[i].sequence);
        effect.duration = 1000;
        effect.sequence_time = 10;
        effect.action_data[0] = effect.action == 900 ? 2 : 1;
        effect.channels.alpha = static_cast<unsigned char>(cases[i].threshold);
        const int initial = effect.lifetime;
        effect.Update();
        assert(effect.lifetime == initial && effect.sequence_time == 11);
        assert(effect.channels.alpha == cases[i].threshold - cases[i].step);
        effect.channels.alpha = static_cast<unsigned char>(cases[i].threshold - 1);
        effect.Update();
        assert(effect.lifetime == initial - 1 && effect.sequence_time == 11);
        assert(effect.channels.alpha == cases[i].threshold - 1);
        test.pool.ClearObjects();
    }
}

void TestRing(Fixture& test) {
    Youmu& actor = test.actor;
    actor.action = 740;
    actor.sounds[50] = 42;
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        YoumuObject& partner = Spawn(actor, 899, 12);
        partner.Update();
        assert(played_sound == 42);
        const size_t count = 8 + 4 * difficulty;
        assert(test.pool.Active().size() == count + 3);
        std::list<CharacterObject*>::const_iterator it = test.pool.Active().begin();
        assert(*it == &partner);
        ++it;
        for (size_t i = 0; i < count; ++i) {
            CharacterObject* orb = *it++;
            assert(orb->action == 930 && orb->sequence == 3);
            assert(orb->parameters[0] == static_cast<float>(i * 360.0f / count));
        }
        assert((*it)->sequence == 7);
        ++it;
        assert((*it)->sequence == 0 && (*it)->position.x == actor.position.x);
        assert((*it)->position.y == actor.position.y + 100);
        test.pool.ClearObjects();
    }
    actor.action = 0;
}

void TestSplit(Fixture& test) {
    Youmu& actor = test.actor;
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        YoumuObject& line = Spawn(actor, 930, 1);
        line.rotation.z = 0;
        line.duration = 1000;
        line.Update();
        assert(actor.split_line_active && actor.split_line_angle == 0);
        assert(actor.split_line_origin.x == 100 && actor.split_line_origin.y == 60);

        YoumuObject& orb = Spawn(actor, 930, 3);
        const int start = orb.lifetime;
        orb.position.x = 150;
        orb.position.y = 111;
        orb.Update();
        assert(orb.lifetime == start && test.pool.Active().size() == 2);
        orb.position.y = 110;
        orb.Update();
        if (difficulty == 0) {
            assert(orb.lifetime == start && test.pool.Active().size() == 2);
        } else {
            const size_t pieces = 1 + 2 * difficulty;
            assert(orb.lifetime == start - 1 && test.pool.Active().size() == pieces + 3);
        }
        line.sequence_time = 10;
        line.Update();
        assert(!actor.split_line_active && line.channels.alpha == 240);
        test.pool.ClearObjects();
    }
    g_Difficulty = 0;
}

void TestBurst(Fixture& test) {
    Youmu& actor = test.actor;
    actor.sounds[4] = 72;
    actor.hp = 1000;
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        for (int sequence = 5; sequence <= 8; sequence += 3) {
            YoumuObject& burst = Spawn(actor, 901, sequence, 30, 20);
            burst.duration = 1000;
            const int life = burst.lifetime;
            static const float angles[] = {120, -60, 30, 210, 75, 165, -15, -105};
            for (int i = 0; i < 16; ++i) {
                burst.Update();
                assert(burst.action_data[0] == i / 2 + 1);
                assert(burst.action_values[0] == angles[i / 2]);
                assert(test.pool.Active().size() == static_cast<size_t>(i / 2 + 2));
            }
            burst.sequence_time = 20;
            burst.Update();
            size_t count = 9 + 1 + 6 + 2;
            if (sequence == 5 || difficulty == 3)
                count += 4;
            assert(test.pool.Active().size() == count && burst.lifetime == life - 1);
            std::list<CharacterObject*>::const_iterator it = test.pool.Active().begin();
            std::advance(it, 16);
            assert((*it)->sequence == (sequence == 5 ? 3 : 4));
            ++it;
            assert((*it)->sequence == 1 && (*it)->parameters[1] == 0.5f);
            assert(played_sound == 72);
            test.pool.ClearObjects();
        }
    }
    g_Difficulty = 0;
}

void TestEmitter(Fixture& test) {
    Youmu& actor = test.actor;
    actor.hp = 1000;
    g_Difficulty = 0;
    YoumuObject& emitter = Spawn(actor, 901, 6, 0, 5);
    assert(emitter.action_data[1] == 30 && emitter.action_data[2] == 4);
    const int life = emitter.lifetime;
    emitter.duration = 1000;
    emitter.action_data[0] = 3;
    emitter.sequence_time = 29;
    emitter.Update();
    assert(emitter.lifetime == life && emitter.sequence_time == 30);
    emitter.Update();
    assert(emitter.lifetime == life - 1 && emitter.action_data[0] == 4);
    assert(emitter.sequence_time == 30 && test.pool.Active().size() == 2);
    test.pool.ClearObjects();

    // The stopping test is part of a successful emission. Starting at the
    // quota skips spawning but leaves this tick's motion and animation intact.
    YoumuObject& capped = Spawn(actor, 901, 6, 0, 5);
    capped.action_data[0] = capped.action_data[2];
    capped.duration = 1000;
    capped.Update();
    assert(capped.lifetime == life && capped.sequence_time == 1);
    assert(test.pool.Active().size() == 1);
    test.pool.ClearObjects();
}

void TestColumn(Fixture& test) {
    Youmu& actor = test.actor;
    YoumuObject& column = Spawn(actor, 902, 7, 0, 25);
    column.duration = 1000;
    column.collision = AttackObject::kBlocked;
    column.collision_limit = 0;
    for (int i = 0; i < 15; ++i)
        column.Update();
    assert(column.collision == AttackObject::kNoContact && column.collision_limit == 1);
    assert(column.action_data[1] == 0 && column.action_data[0] == 15);
    assert(test.pool.Active().size() == 5);
    for (int i = 0; i < 11; ++i)
        column.Update();
    assert(column.sequence == 8 && !column.collision_limit && column.sequence_time == 0);
    assert(test.pool.Active().size() == 9);
    test.pool.ClearObjects();

    YoumuObject& spark = Spawn(actor, 902, 10);
    spark.duration = 1000;
    spark.speed.y = -3;
    spark.action_values[0] = -0.1f;
    spark.rotation.z = 0;
    spark.Update();
    assert(spark.speed.y == -3 && spark.position.y == 57);
    assert(spark.rotation.z == -0.5f && spark.channels.alpha == 255);
    spark.sequence_time = 300;
    spark.Update();
    assert(!spark.collision_limit && spark.channels.alpha == 250);
    test.pool.ClearObjects();
}

void TestEntrance(Fixture& test) {
    Youmu& actor = test.actor;
    actor.unknown_86c[0] = 0;
    actor.unknown_86c[1] = 0;
    YoumuObject& arrival = Spawn(actor, 999, 0, 5, 2);
    arrival.Update();
    assert(actor.position.x == 100 && arrival.position.x == 105);
    assert(arrival.position.y == 62 && arrival.sequence == 1);
    assert(arrival.speed.x == 17.5f && arrival.speed.y == 15 && arrival.gravity.y == 0.2f);
    arrival.Update();
    assert(actor.position.x == 105 && arrival.position.x == 122.5f);
    assert(arrival.speed.y == 14.8f);
    test.pool.ClearObjects();

    YoumuObject& landing = Spawn(actor, 999, 3);
    landing.position.y = 2;
    landing.Update();
    assert(landing.position.y == 0 && actor.unknown_86c[0] == 1);
    assert(landing.sequence == 4 && !landing.speed.y && !landing.gravity.y);
    landing.SetSequence(5);
    actor.unknown_86c[1] = 1;
    landing.direction = -1;
    landing.Update();
    assert(landing.sequence == 6 && landing.direction == 1);
    test.pool.ClearObjects();
    actor.unknown_86c[0] = actor.unknown_86c[1] = 0;
}

// One synthetic action table and one real object pool per check. Keep
// actor state, active objects and played sounds independent across tests.
void Run(void (*check)(Fixture&)) {
    Fixture test(kYoumu, 13);
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    check(test);
}

} // namespace

int main() {
    Run(TestVolley);
    Run(TestAura);
    Run(TestArcFade);
    Run(TestWaves);
    Run(TestDashTrail);
    Run(TestShockwave);
    Run(TestVerticalTrail);
    Run(TestTrails);

    Run(TestSpellArc);
    Run(TestSpin);
    Run(TestStream);
    Run(TestOrbitImpact);

    Run(TestCompanion);
    Run(TestCommands);
    Run(TestEcho);
    Run(TestChargeTrail);

    Run(TestBeam);
    Run(TestFadeEndpoints);
    Run(TestRing);
    Run(TestSplit);
    Run(TestBurst);
    Run(TestEmitter);
    Run(TestColumn);
    Run(TestEntrance);
}
