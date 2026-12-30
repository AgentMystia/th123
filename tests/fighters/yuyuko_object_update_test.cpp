#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/yuyuko.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<YuyukoObject>::~CHandleManagerEx();
void Yuyuko::Update() { assert(false); }
void Yuyuko::InitializeAction() { assert(false); }
void Yuyuko::HandleInput() { assert(false); }
void Yuyuko::CpuInput() { assert(false); }
void Yuyuko::StoryInput() { assert(false); }
bool Yuyuko::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Yuyuko, YuyukoObject> Fixture;
typedef YuyukoObject Object;
const CharacterId kActor = kYuyuko;
const int kDrain = 4;

} // namespace

#include "butterfly_object_checks.h"

namespace {

void TestMine(Fixture& test) {
    for (int level = 1; level <= 3; ++level) {
        test.actor.skill_levels[8] = static_cast<char>(level);
        Object& mine = Hold(test, 812, 0);
        mine.sequence_time = 89;
        mine.Update();
        assert(mine.lifetime == 1 && test.pool.Active().size() == 1);
        mine.Update();
        assert(!mine.lifetime && test.pool.Active().size() == 6);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        Object& core = *static_cast<Object*>(*++it);
        assert(core.sequence == (level == 1 ? 1 : level + 2));
        for (int i = 0; i < 4; ++i) {
            assert((*++it)->sequence == (i < 2 ? 2 : 3));
        }
        core.duration = 1000;
        core.sequence_time = level == 1 ? 2 : level == 2 ? 3 : 5;
        core.Update();
        assert(!core.collision_limit && core.scale.x == 0.8f);
        test.pool.ClearObjects();
    }
}

void TestSteering(Fixture& test) {
    test.actor.skill_levels[6] = 2;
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
    assert(orb.action_data[0] == 1 && orb.channels.alpha == 255);
    orb.action_data[1] = 45;
    orb.Update();
    assert(orb.action_data[0] == 2 && orb.channels.alpha == 230);
    line.collision_limit = 0;
    line.Update();
    assert(line.action_values[0] == 230);
}

void TestEmitters(Fixture& test) {
    test.actor.action = 601;
    test.actor.sequence_time = 48;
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

    test.actor.sequence_time = 49;
    test.actor.position.x = 420;
    aura.Update();
    assert(aura.action_data[0] == 2 && aura.position.x == 505);
    test.actor.position.x = 400;
    Object& column = Hold(test, 854, 4);
    column.sequence_time = 21;
    column.Update();
    assert(column.action_data[1] == 1 && test.pool.Active().size() == 6);
    assert(Last(test).sequence == 3 && Last(test).layer == 1);
    assert(column.speed.x == 0.1f);
    column.action_data[1] = 209;
    column.Update();
    assert(column.action_data[0] == 2 && column.sequence_time == 22);
}

void TestLeap(Fixture& test) {
    test.actor.skill_levels[9] = 2;
    Object& leap = Hold(test, 817, 1, 4, 0, 1);
    leap.sequence_time = 1;
    leap.position.y = 0;
    leap.Update();
    assert(leap.action_data[0] == 2 && !leap.speed.x && !leap.speed.y);
    assert(!leap.collision_limit && leap.scale.x == 0.8f);
    leap.scale.x = 0.1f;
    leap.Update();
    assert(leap.sequence == 5 && !leap.parameters[3] && !leap.scale.x);
    leap.duration = 1000;
    leap.sequence_time = 19;
    leap.Update();
    assert(leap.position.x == 94 && leap.speed.x == -6);
    leap.Update();
    assert(leap.sequence == 1 && leap.action_data[0] == 0 && leap.collision_limit == 1);
    assert(!leap.speed.x && !leap.speed.y && !leap.sequence_time);
    leap.duration = 1000;
    leap.scale.x = 0.9f;
    leap.collision = Object::kGrazed;
    leap.Update();
    assert(leap.graze_count == 1 && leap.collision == Object::kNoContact);
    assert(leap.action_data[0] == 1 && leap.scale.x == 1 && Last(test).sequence == 3);
    assert(leap.speed.x >= 10 && leap.speed.x < 14 && leap.speed.y >= 9.25f && leap.speed.y < 15.25f);
    leap.collision = Object::kGrazed;
    leap.Update();
    assert(!leap.lifetime && leap.graze_count == 2 && test.pool.Active().size() == 7);
    assert(Last(test).sequence == 2 && Last(test).parameters[1] >= 2 && Last(test).parameters[1] < 6);
}

void TestCapture(Fixture& test) {
    test.actor.action = 550;
    test.actor.sequence = 3;
    Object& effect = Hold(test, 822, 0);
    effect.Update();
    assert(effect.position.x == 467 && effect.position.y == 210 && effect.channels.alpha == 10);
    assert(Last(test).sequence == 1 && Last(test).parameters[1] >= 7.5f);
    test.actor.sequence = 1;
    effect.Update();
    assert(effect.action_data[0] == 2);
    effect.Update();
    assert(effect.channels.alpha == 2);
    Object& ring = Hold(test, 822, 2);
    ring.Update();
    assert(ring.position.x == 451 && ring.position.y == 217);
    assert(Last(test).parameters[1] >= 2.5f && Last(test).parameters[1] < 5);

    test.actor.state[Yuyuko::kCaptureTimer] = 0;
    test.actor.state[Yuyuko::kCaptureCount] = 1;
    g_BattleFrame = 0;
    Object& orb = Hold(test, 822, 3, 0, 0, 0);
    orb.Update();
    assert(orb.trail && orb.action_values[3] == 500 && orb.action_values[4] == 160);
    assert(orb.speed.x == 0.1f && orb.speed.y == 0.1f);
    test.actor.state[Yuyuko::kCaptureTimer] = 1;
    orb.Update();
    assert(orb.sequence == 4 && orb.collision_limit == 1 && Last(test).sequence == 5);
    orb.collision_limit = 0;
    orb.Update();
    assert(orb.sequence == 6 && !orb.sequence_time);
    test.actor.state[Yuyuko::kCaptureTimer] = 0;
    orb.Update();
    assert(orb.sequence == 3 && !orb.collision_limit && Last(test).sequence == 5);
    orb.duration = 1000;
    orb.action_data[0] = 1;
    orb.action_values[0] = 25;
    orb.channels.alpha = 10;
    orb.Update();
    assert(!orb.action_values[0] && orb.channels.alpha == 10);
    orb.Update();
    assert(!orb.channels.alpha && test.actor.state[Yuyuko::kCaptureCount] == 1);
    orb.Update();
    assert(!orb.lifetime && !test.actor.state[Yuyuko::kCaptureCount]);
    Object& fading = Hold(test, 822, 4);
    fading.action_data[0] = 1;
    fading.channels.alpha = 9;
    fading.Update();
    assert(!fading.lifetime && !test.actor.state[Yuyuko::kCaptureCount]);
}

void TestSource(Fixture& test) {
    test.actor.action = 570;
    Object& link = Hold(test, 827, 0);
    link.Update();
    assert(link.position.x == 400 && link.position.y == 60 && link.skill_index == 11);
    test.actor.action = 0;
    test.actor.position.x += 50;
    link.Update();
    assert(link.position.x == 400 && link.action_data[0] == 1 && link.sequence_time == 1);
    link.duration = link.frame_time + 1;
    link.Update();
    assert(link.sequence == 1 && !link.lifetime);
}

void TestPetals(Fixture& test) {
    test.actor.action = 609;
    test.actor.hit_stop = 1;
    Object& effect = Hold(test, 859, 0);
    effect.Update();
    assert(!effect.sequence_time && effect.position.x == 400 && effect.position.y == 60);
    test.actor.hit_stop = 0;
    test.actor.sequence = 2;
    Object& ring = Hold(test, 859, 2);
    ring.Update();
    assert(ring.action_data[0] == 1 && ring.channels.alpha == 10 && Near(ring.scale.x, 1.12f));
    assert(test.pool.Active().size() == 4 && Last(test).sequence == 1);
    Object& petal = Last(test);
    assert(petal.parameters[1] >= 15 && petal.parameters[1] < 22);
    petal.duration = 1000;
    petal.Update();
    assert(petal.channels.alpha == 20);
    petal.sequence_time = 15;
    petal.Update();
    assert(petal.channels.alpha == 16);
    test.actor.frame = 7;
    ring.Update();
    assert(ring.action_data[0] == 2 && !ring.channels.alpha && ring.lifetime == 1);
    ring.Update();
    assert(!ring.lifetime);
}

void TestOrbitBlades(Fixture& test) {
    test.actor.action = 619;
    test.actor.action_values[0] = 0;
    test.actor.action_data[3] = 1;
    test.actor.state[Yuyuko::kOrbitLevel] = 3;
    Object& blade = Hold(test, 869, 2, 0, 75, 40);
    Object& light = Last(test);
    assert(light.sequence == 1 && light.linked_parent == &blade);
    light.duration = 1000;
    blade.Update();
    assert(blade.action_data[0] == 1 && blade.collision_limit == 1);
    assert(blade.rotation.z == -50 && blade.position.x == 475 && blade.position.y == 60);
    assert(Near(blade.scale.y, 0.15f));
    light.Update();
    assert(light.position.x == 475 && light.layer == blade.layer && light.scale.x == 0.2f);
    blade.scale.y = 3;
    blade.collision = Object::kHitContact;
    blade.action_data[1] = 17;
    blade.Update();
    assert(blade.scale.y == 2.75f && blade.collision == Object::kNoContact && !blade.action_data[1]);
    test.actor.sequence = 3;
    blade.Update();
    assert(blade.action_data[0] == 2 && !blade.collision_limit && blade.channels.alpha == 247);
    light.Update();
    light.Update();
    assert(light.action_data[0] == 1 && light.channels.alpha == 245);

    Object& shard = Hold(test, 869, 9);
    Object& halo = Last(test);
    assert(halo.sequence == 10 && halo.linked_parent == &shard);
    shard.Update();
    assert(shard.position.x == 104.25f && Near(shard.scale.x, 0.77f));
    halo.duration = 1000;
    halo.Update();
    assert(halo.position.x == 108.5f && halo.channels.alpha == 192);
    shard.sequence_time = 120;
    shard.Update();
    assert(!shard.lifetime && Last(test).action == 800 && Last(test).sequence == 7);
}

void TestStoryOrbit(Fixture& test) {
    Object& easy = Hold(test, 900, 0, 2, 153);
    easy.Update();
    assert(easy.sequence == 2 && !easy.action_data[0] && !easy.sequence_time);
    g_Difficulty = 1;
    Object& orb = Hold(test, 900, 0, 2, 153);
    orb.Update();
    assert(orb.sequence == 1 && orb.collision_limit == 1 && orb.parameters[1] == 150);
    assert(orb.position.x == 600 && orb.position.y == 230 && Last(test).sequence == 3);
    orb.duration = 1000;
    orb.collision = Object::kHitContact;
    orb.action_data[0] = 9;
    orb.Update();
    assert(orb.collision == Object::kNoContact && !orb.action_data[0] && orb.action_values[4] == 0.5f);
    orb.sequence_time = 300;
    orb.Update();
    assert(orb.sequence == 2 && !orb.sequence_time);
    test.actor.action = 710;
    Object& glow = Hold(test, 900, 4);
    glow.channels.alpha = 246;
    glow.Update();
    assert(glow.action_data[0] == 1 && glow.position.x == 450 && glow.position.y == 230);
    test.actor.sequence = 2;
    glow.Update();
    assert(glow.action_data[0] == 2 && glow.channels.alpha == 242);
}

void TestStoryBounce(Fixture& test) {
    test.actor.sounds[11] = 63;
    Object& emitter = Hold(test, 901, 0, 0, 4);
    emitter.sequence_time = 1;
    emitter.Update();
    assert(emitter.position.x == 104 && Near(emitter.parameters[1], 4.05f));
    g_Camera.right = 104;
    emitter.Update();
    assert(!emitter.lifetime && test.pool.Active().size() == 9 && played_sound == 63);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    Object* first = 0;
    float angle = 0;
    for (int i = 0; i < 3; ++i) {
        Object& rock = *static_cast<Object*>(*++it);
        assert(rock.action == 902 && rock.sequence == 0);
        if (i == 0) {
            first = &rock;
        } else {
            assert(rock.parameters[0] == angle + 15);
        }
        angle = rock.parameters[0];
        assert(static_cast<Object*>(*++it)->linked_parent == &rock);
    }
    Object& flare = *static_cast<Object*>(*++it);
    assert(flare.sequence == 5 && Last(test).sequence == 4);
    assert(flare.parameters[0] == angle && Last(test).parameters[1] == flare.parameters[1]);
    first->duration = 1000;
    float previous = first->parameters[1];
    first->Update();
    assert(Near(first->parameters[1], previous + 0.05f));
    first->collision = Object::kHitContact;
    first->Update();
    assert(!first->lifetime && Last(test).action == 902 && Last(test).sequence == 4);
}

void TestStoryPortal(Fixture& test) {
    Object& ring = Hold(test, 920, 0, 0, 102);
    ring.channels.alpha = 252;
    ring.Update();
    assert(ring.sequence == 1 && ring.parameters[1] == 100 && ring.parameters[0] == 4);
    ring.duration = 1000;
    ring.sequence_time = 120;
    ring.Update();
    assert(ring.sequence == 2 && Last(test).action == 800 && Last(test).sequence == 4);
    test.actor.action = 731;
    Object& portal = Hold(test, 922, 0);
    portal.sequence_time = 60;
    portal.Update();
    assert(!portal.action_values[0] && !portal.action_values[1]);
    assert(Last(test).sequence == 1 && Last(test).layer == -1);
    Object& flare = Last(test);
    flare.duration = 1000;
    flare.Update();
    assert(Near(flare.scale.x, 1.4f) && flare.channels.alpha == 249);
    test.actor.action = 0;
    portal.Update();
    assert(!portal.lifetime);
    Object& emitter = Hold(test, 980, 0, 0, 2);
    emitter.Update();
    assert(Last(test).action == 980 && Last(test).sequence == 1 && !Last(test).channels.alpha);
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
    Run(TestLeap);
    Run(TestCapture);
    Run(TestSource);
    Run(TestPetals);
    Run(TestOrbitBlades);
    Run(TestStoryOrbit);
    Run(TestStoryBounce);
    Run(TestStoryPortal);
    Run(TestGuard);
    return 0;
}
