#include "../battle/test_support.h"

#include "fighters/character_object.h"
#include "fighters/object_trail.h"
#include "../support/direct_input_stub.h"

ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }

namespace {

class Owner : public CharacterEx {
public:
    Owner() {
        action = 0;
        direction = -1;
        position.x = 90;
        position.y = 35;
        max_hp = hp = 10000;
        time_stop = 0;
        airborne = false;
        story_armor_state = 0;
        story_countdown = 0;
    }

    virtual void Update() { assert(false); }
    virtual void InitializeAction() { assert(false); }
    virtual bool HandleCustomEvent(int) { assert(false); return false; }
    virtual void HandleInput() { assert(false); }
    virtual void CpuInput() { assert(false); }
    virtual void StoryInput() { assert(false); }
};

struct SpawnRecord {
    short id;
    float x;
    float y;
    char direction;
    char layer;
    float args[3];
    bool child;
};

// Keep real movement, state changes and timing. Record animation requests and
// copies of each spawn's arguments, leaving the asset and pool lookups out.
class Probe : public CharacterObjectExBase {
public:
    explicit Probe(Owner& player) : spawns(0) {
        source = controller = owner = opponent = &player;
        source_object = 0;
        parameters = new float[4]();
        action = 0;
        SetSequence(0);
        lifetime = 1;
        direction = 1;
        layer = -1;
        position.x = 50;
        position.y = 75;
        speed.x = speed.y = gravity.x = gravity.y = 0;
        graze_count = cancel_count = 0;
        frame_data = attack_frame = &data;
        data.effect_x = 14;
        data.effect_y = -16;
    }

    void Start(short id, int index) {
        action = id;
        parameters[2] = static_cast<float>(index);
        InitializeAction();
    }

    virtual void Update() { UpdateCommonAction(); }
    virtual void InitializeAction() { InitializeCommonAction(); }
    virtual void SetSequence(short index) {
        sequence = index;
        frame = frame_time = sequence_time = 0;
        duration = 60;
    }
    virtual bool NextSequence() {
        SetSequence(sequence + 1);
        return false;
    }
    virtual void SetFrame(short index) { frame = index; }

    virtual CharacterObject* Spawn(short id, float x, float y, char facing, char order,
                                   const float* args, int count) {
        assert(spawns < 24 && count == 3);
        SpawnRecord& record = spawned[spawns++];
        record.id = id;
        record.x = x;
        record.y = y;
        record.direction = facing;
        record.layer = order;
        memcpy(record.args, args, sizeof(record.args));
        record.child = false;
        return 0;
    }
    virtual CharacterObject* SpawnChild(short id, float x, float y, char facing, char order,
                                        const float* args, int count) {
        Spawn(id, x, y, facing, order, args, count);
        spawned[spawns - 1].child = true;
        return 0;
    }

    CharacterFrameData data;
    int spawns;
    SpawnRecord spawned[24];
};

void TestMotion() {
    Owner owner;
    Probe object(owner);
    object.TransformPolar(0, 4, 90, 2, 3);
    assert(object.transformed_length == 8 && object.transformed_angle == -90);
    object.speed.x = 4;
    object.speed.y = -3;
    object.FollowSource(6, 2);
    assert(object.position.x == 80 && object.position.y == 34);
    assert(object.direction == -1 && !object.IsLanding());
    object.position.y = 0;
    assert(object.IsLanding());
    object.speed.y = 0;
    assert(!object.IsLanding());

    // Negative facing makes a target on the left lie straight ahead.
    owner.position.x = 60;
    owner.position.y = -10;
    object.parameters[0] = 350;
    object.TurnTowardOpponent(0, 6, 10);
    assert(object.parameters[0] == 356);
    object.TurnTowardOpponent(0, 6, 10);
    assert(object.parameters[0] == 0);
    object.TurnTowardOpponent(-30, 5, 10);
    assert(object.parameters[0] == -5);
}

void TestCollisionLimits() {
    Owner owner;
    Probe object(owner);
    object.collision = 6;
    assert(!object.CheckGraze(2));
    assert(!object.collision && object.collision_limit == 1 && object.graze_count == 1);
    object.collision = 6;
    assert(object.CheckGraze(2));
    assert(object.collision == 6 && object.collision_limit == 1 && object.graze_count == 2);
    object.collision = 8;
    assert(!object.CheckCancel(0));
    assert(!object.collision && object.collision_limit == 2 && object.cancel_count == 1);
    object.collision = 4;
    assert(object.CheckCancel(0) && !object.collision_limit);

    owner.action = 49;
    assert(!object.SpawnOnHit(0, 0, 0));
    owner.action = 50;
    assert(object.SpawnOnHit(0, 0, 0));
    owner.action = 70;
    assert(!object.SpawnOnHit(1, 0, 0));
    owner.action = 71;
    assert(object.SpawnOnHit(1, 0, 0));
    owner.action = 149;
    assert(object.SpawnOnHit(0, 0, 0) && !object.SpawnOnHit(2, 0, 0));
    owner.action = 150;
    assert(!object.SpawnOnHit(0, 0, 0) && !object.SpawnOnHit(1, 0, 0));
}

void TestParticles() {
    Owner owner;
    Probe emitter(owner);
    emitter.parameters[1] = 3;
    emitter.InitializeParticles();
    assert(emitter.action_data[0] == -40 && emitter.action_data[1] == 40);
    for (int i = 0; i <= 3; ++i) {
        emitter.sequence_time = i;
        emitter.UpdateParticles();
    }
    assert(emitter.spawns == 2 && !emitter.lifetime);
    assert(emitter.spawned[0].id == 980 && emitter.spawned[0].layer == -1);
    assert(emitter.spawned[0].args[0] == emitter.action_values[0]);
    assert(emitter.spawned[1].args[1] == 1 && emitter.spawned[1].args[2] == 1);

    Probe particle(owner);
    particle.parameters[1] = 4;
    particle.parameters[2] = 1;
    particle.InitializeParticles();
    assert(particle.speed.x == 4 && particle.speed.y == 1);
    assert(!particle.channels.alpha && particle.sequence == 1);
    particle.channels.alpha = 71;
    particle.SetHue(0);
    assert(particle.color == 0x47ff0000);
    particle.SetHue(240);
    assert(particle.color == 0x470000ff);
    particle.SetHue(480);
    assert(particle.color == 0x4700ff00);
    particle.action_data[0] = 0;
    particle.channels.alpha = 251;
    particle.UpdateParticles();
    assert(particle.action_data[0] == 1 && particle.channels.alpha == 255);
    assert(particle.position.x > 53 && particle.position.y > 76);
    particle.channels.alpha = 3;
    particle.UpdateParticles();
    assert(!particle.lifetime);
}

void TestObjectSetup() {
    Owner owner;
    Probe burst(owner);
    burst.action_data[4] = burst.collision_limit = 3;
    burst.action_values[4] = 9;
    burst.Start(1016, 1);
    assert(burst.spawns == 12 && !burst.scale.x && !burst.scale.y);
    assert(!burst.action_data[4] && !burst.action_values[4] && !burst.collision_limit);
    for (int i = 0; i < burst.spawns; ++i) {
        const SpawnRecord& record = burst.spawned[i];
        assert(record.id == 1016 && record.layer == 1 && record.direction == 1);
        assert(record.args[0] <= 0 && record.args[0] > -180);
        assert(record.args[1] >= 13 && record.args[1] < 20.5f && record.args[2] == 3);
    }

    Probe gauge(owner);
    gauge.Start(1201, 2);
    assert(gauge.center.x == 14 && gauge.center.y == -16);
    assert(gauge.ignore_time_stop && gauge.screen_space);

    Probe counter(owner);
    counter.Start(1203, 0);
    assert(counter.spawns == 2 && counter.spawned[0].y == 85);
    assert(counter.spawned[0].args[2] == 1 && counter.spawned[1].args[2] == 3);
    owner.story_countdown = 27;
    counter.Start(1203, 1);
    assert(counter.sequence == 1 && counter.frame == 2);
    owner.story_countdown = 9;
    counter.Start(1203, 3);
    assert(counter.sequence == 4 && counter.frame == 9 && counter.position.x == 33);
    owner.hp = 0;
    counter.Start(1203, 0);
    assert(!counter.lifetime && counter.spawns == 2);
}

void TestTimeAndCollisions() {
    Owner owner;
    Probe grayscale(owner);
    owner.time_stop = 1;
    owner.grayscale_time = 30;
    grayscale.Start(1002, 0);
    grayscale.Tick();
    assert(grayscale.channels.alpha == 25);
    owner.grayscale_time = 0;
    grayscale.Tick();
    assert(grayscale.channels.alpha == 15);
    grayscale.Tick();
    grayscale.Tick();
    assert(!grayscale.lifetime);

    Probe shield(owner);
    shield.Start(1006, 1);
    shield.collision = 4;
    shield.Tick();
    assert(!shield.sequence_time && shield.collision == 4);
    owner.time_stop = 0;
    shield.Tick();
    assert(shield.sequence_time == 1 && !shield.collision && shield.collision_limit == 1);
    assert(shield.position.x == owner.position.x && shield.direction == owner.direction);
    shield.sequence_time = 360;
    shield.Tick();
    assert(!shield.collision_limit && shield.channels.alpha == 240);

    Probe homing(owner);
    homing.Start(1007, 1);
    homing.parameters[1] = 8;
    homing.sequence_time = 1;
    homing.collision = 6;
    homing.graze_count = 4;
    homing.Tick();
    assert(homing.graze_count == 5 && !homing.lifetime && homing.spawns == 6);
    assert(homing.spawned[0].id == 1007 && homing.spawned[5].args[2] == 3);

    Probe weight(owner);
    weight.Start(1020, 1);
    weight.position.y = 0;
    weight.Tick();
    assert(weight.sequence == 2 && !weight.speed.y && weight.spawns == 19);
    assert(weight.spawned[0].x == 640 && weight.spawned[0].args[2] == 7);
    assert(weight.spawned[18].args[0] >= 340 && weight.spawned[18].args[2] == 8);
    assert(capture.sound == 71 && capture.sound_count == 2);
}

void TestAttachedEffects() {
    Owner owner;
    Probe healing(owner);
    owner.weather_healing = 1;
    healing.Start(1110, 0);
    healing.Tick();
    assert(healing.position.x == 90 && healing.position.y == 0);
    assert(healing.spawns == 1 && healing.spawned[0].args[2] == 1);
    assert(healing.channels.alpha == 20 && !healing.action_data[0]);
    owner.weather_healing = 0;
    healing.Tick();
    assert(healing.action_data[0] == 1);
    healing.Tick();
    assert(healing.channels.alpha == 30 && healing.scale.x < 1);

    Probe ring(owner);
    owner.story_armor_icon = 1;
    ring.Start(1202, 1);
    assert(ring.spawns == 1 && ring.spawned[0].child && ring.spawned[0].args[2] == 4);
    ring.Tick();
    assert(ring.position.x == 90 && ring.position.y == 135 && ring.channels.alpha == 10);
    Probe child(owner);
    child.source_object = &ring;
    child.Start(1202, 4);
    child.Tick();
    assert(child.position.x == 90 && child.position.y == 135 && child.channels.alpha == 10);
    ring.SetSequence(2);
    child.Tick();
    assert(child.sequence == 5);
    child.source_object = 0;
    child.Tick();
    assert(!child.lifetime);
}

void TestDamping() {
    Owner owner;
    Probe burst(owner);
    burst.parameters[1] = 10;
    burst.Start(1016, 2);
    burst.rotation.z = 10;
    burst.action_values[0] = 5;
    burst.Tick();
    assert(burst.rotation.z == 15 && burst.action_values[0] == 4.9f);
    assert(burst.parameters[1] > 9.69f && burst.parameters[1] < 9.71f);
    assert(burst.position.x > 59.69f && burst.position.x < 59.71f);

    Probe digits(owner);
    digits.Start(1203, 6);
    digits.Tick();
    assert(digits.scale.x == 0.75f && digits.scale.y == 0.75f);
    assert(digits.action_values[0] == 0.23f && digits.channels.alpha == 245);
}

void TestHudEffects() {
    Owner owner;
    Probe gauge(owner);
    gauge.Start(1201, 0);
    assert(gauge.spawns == 1 && gauge.spawned[0].args[2] == 1);
    owner.accumulated_damage = 8500;
    gauge.Tick();
    assert(gauge.render_mode == kColor && gauge.action_values[0] == 8);
    owner.story_armor_state = 2;
    gauge.Tick();
    assert(gauge.frame == 1 && gauge.action_data[0] == 1 && gauge.spawns == 2);
    owner.hp = 0;
    gauge.Tick();
    assert(!gauge.lifetime && gauge.spawns == 3 && gauge.spawned[2].args[2] == 2);

    // The hold timer starts on the same tick that alpha saturates.
    Probe overlay(owner);
    overlay.parameters[0] = 200;
    overlay.parameters[1] = 2;
    overlay.parameters[3] = 3;
    overlay.Start(1250, 128);
    assert(overlay.sequence == 3 && overlay.screen_space && overlay.ignore_time_stop);
    overlay.Tick();
    assert(overlay.channels.alpha == 200);
    overlay.Tick();
    assert(overlay.channels.alpha == 255 && overlay.parameters[1] == 1);
    overlay.Tick();
    assert(overlay.channels.alpha == 127 && overlay.action_data[0] == 2);
    overlay.Tick();
    assert(!overlay.lifetime);

    Probe glow(owner);
    glow.Start(1260, 0);
    glow.channels.alpha = 246;
    glow.Tick();
    assert(glow.channels.alpha == 255 && glow.action_data[0] == 1);
    glow.Tick();
    assert(glow.channels.alpha == 245);
}

} // namespace

int main() {
    TestMotion();
    TestCollisionLimits();
    TestParticles();
    TestObjectSetup();
    TestTimeAndCollisions();
    TestAttachedEffects();
    TestDamping();
    TestHudEffects();
    return 0;
}
