#pragma once

// Both drivers supply Fixture and Object for their own actor and pool.
// Recreate these objects for each check so sequence changes, links and
// random draws cannot depend on which tests ran previously.
namespace {

Object& Hold(Fixture& test, short action, int sequence, float angle = 0,
             float speed = 4, float time = 120) {
    float args[] = {angle, speed, static_cast<float>(sequence), time};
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

void TestRock(Fixture& test) {
    Object& rock = Hold(test, 800, 2);
    Object& light = Last(test);
    assert(light.sequence == 10 && light.linked_parent == &rock);
    light.duration = 1000;
    rock.Update();
    assert(Near(rock.position.x, 104.2f) && Near(rock.scale.x, 0.12f));
    light.Update();
    assert(Near(light.position.x, 108.4f) && light.position.y == 60);
    assert(light.scale.x == 1 && light.scale.y == 1);
    rock.sequence_time = 119;
    rock.Update();
    assert(rock.sequence_time == 120 && rock.lifetime == 1);
    rock.Update();
    assert(!rock.lifetime && test.pool.Active().size() == 6);
    assert(Last(test).sequence == 6 && Last(test).layer == 1);
    Object& slow = Hold(test, 800, 13);
    slow.sequence_time = 60;
    slow.Update();
    assert(!slow.lifetime && test.pool.Active().size() == 11 && Last(test).sequence == 5);
    Object& canceled = Hold(test, 800, 1);
    canceled.collision = Object::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && !canceled.sequence_time && canceled.position.x == 100);
}

void TestSeeker(Fixture& test) {
    Object& shot = Hold(test, 801, 1);
    shot.Update();
    assert(shot.trail && Near(shot.speed.x, 4.3f) && shot.speed.y == (kActor == kYuyuko ? 0.2f : 0.3f));
    shot.graze_count = 4;
    shot.collision = Object::kGrazed;
    shot.Update();
    assert(!shot.lifetime && shot.graze_count == 5 && shot.sequence_time == 1);
    Object& puff = Hold(test, 801, 2);
    puff.action_values[0] = 0.5f;
    puff.Update();
    assert(puff.speed.y == 0.5f && Near(puff.action_values[0], 0.7f));
    puff.Update();
    assert(Near(puff.speed.y, 0.7f) && Near(puff.position.y, 61.2f));
    Object& seeker = Hold(test, 801, 3, 0, 0.5f);
    seeker.Update();
    assert(seeker.action_data[0] == 1 && seeker.parameters[1] == 0.05f);
    assert(Last(test).sequence == 4 && Last(test).layer == -1);
    test.actor.action = 411;
    test.actor.sequence = test.actor.frame = 0;
    seeker.Update();
    assert(seeker.action_data[0] == 2 && !seeker.collision_limit && seeker.channels.alpha == 240);
}

void TestSplit(Fixture& test) {
    test.actor.sounds[11] = 91;
    Object& rock = Hold(test, 810, 12, 0, 4, 2);
    rock.sequence_time = 1;
    rock.Update();
    assert(rock.position.x == 104 && test.pool.Active().size() == 1);
    g_Camera.right = 104;
    rock.Update();
    assert(!rock.lifetime && played_sound == 91 && test.pool.Active().size() == 7);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    float last = 0;
    short type = 0;
    for (int i = 0; i < 3; ++i) {
        Object& child = *static_cast<Object*>(*++it);
        if (i == 0) {
            type = child.sequence;
            if (kActor == kYuyuko) {
                assert(type == 2);
            }
        } else {
            assert(child.sequence == type && Near(child.parameters[0], last + 15));
        }
        last = child.parameters[0];
        assert(child.parameters[1] == 0 && child.position.x == 104);
        assert(static_cast<Object*>(*++it)->linked_parent == &child);
    }
}

void TestLink(Fixture& test) {
    test.actor.skill_levels[4] = 0;
    Object& fan = Hold(test, 811, 14);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    Object& rock = *static_cast<Object*>(*++it);
    Object& link = *static_cast<Object*>(*++it);
    rock.duration = link.duration = 1000;
    rock.sequence_time = 1;
    rock.Update();
    link.Update();
    assert(link.position.x == 140 && link.scale.x == 1.25f);
    assert(link.extra_box && link.extra_box->box.x1 == 0);
    link.collision_limit = 0;
    link.Update();
    assert(link.extra_box->box.x1 == -40 && rock.action_data[0] == 1);
    assert(link.channels.alpha == 245 && !fan.action_data[1]);
    rock.Update();
    rock.Update();
    assert(fan.action_data[1] == 1 && test.pool.Active().size() == 15);
    assert(!rock.speed.x && !rock.speed.y);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    Object& detached = Hold(test, 811, 0);
    detached.action_data[0] = 1;
    detached.Update();
    assert(!detached.lifetime && !detached.linked_parent);
#endif
}

void TestBeam(Fixture& test) {
    test.actor.action = 520;
    test.actor.frame = 1;
    Object& glow = Hold(test, 815, 0);
    glow.Update();
    assert(glow.position.x == 495 && glow.position.y == 205 && !glow.action_data[0]);
    test.actor.frame = 17;
    glow.Update();
    assert(glow.action_data[0] == 1 && glow.action_data[1] == 1 && glow.scale.x == 0.9f);
    glow.action_data[1] = 10;
    glow.channels.alpha = 30;
    glow.Update();
    assert(glow.channels.alpha == 15 && glow.channels.blue == 240 && glow.channels.green == 240);
    glow.Update();
    assert(!glow.lifetime && glow.channels.alpha == 15);

    test.actor.frame = 10;
    Object& beam = Hold(test, 815, 1, 45);
    beam.frame = 1;
    beam.collision = Object::kGrazed;
    beam.action_values[0] = 89;
    beam.action_values[1] = 85;
    beam.Update();
    assert(beam.rotation.z == 45 && beam.scale.y == 2 && beam.collision_limit == 6);
    assert(beam.collision == Object::kNoContact);
    assert(beam.graze_count == (kActor == kYuyuko ? 1 : 0));
}

void TestBurst(Fixture& test) {
    for (int level = 2; level <= 4; ++level) {
        test.actor.skill_levels[5] = static_cast<char>(level);
        Object& beam = Hold(test, 816, 12);
        assert(test.pool.Active().size() == 3);
        beam.sequence_time = 1;
        beam.Update();
        assert(beam.extra_box && beam.extra_box->box.x2 == 125);
        assert(test.pool.Active().size() == (level == 4 ? 7 : 3));
        beam.sequence_time = 6;
        beam.Update();
        Object& overlay = Last(test);
        assert(overlay.sequence == 8 && overlay.linked_parent);
        Object& wave = *overlay.linked_parent;
        assert(wave.sequence == 16 && wave.parameters[1] == level * 3 - 2);
        wave.duration = 1000;
        wave.channels.alpha = 235;
        wave.Update();
        assert(wave.channels.alpha == 255 && !wave.collision_limit);
        wave.Update();
        assert(wave.action_data[0] == 2 && wave.collision_limit == 1);
        test.pool.ClearObjects();
    }
}

void TestBurstExpansion(Fixture& test) {
    const short actions[] = {816, 857};
    for (int i = 0; i < 2; ++i) {
        Object& ring = Hold(test, actions[i], 14 + i, 0, 0.25f);
        ring.sequence_time = 9;
        ring.Update();
        assert(ring.scale.x == 1.25f && ring.scale.y == ring.scale.x);
        assert(Near(ring.parameters[1], 0.2125f) && ring.channels.alpha == 255);
        ring.parameters[1] = 0.04f;
        ring.channels.alpha = 10;
        ring.Update();
        assert(Near(ring.scale.x, 1.29f) && ring.parameters[1] == 0.05f);
        assert(!ring.channels.alpha && ring.lifetime == 1);
        ring.Update();
        assert(Near(ring.scale.y, 1.34f) && !ring.lifetime && ring.sequence_time == 11);
    }
}

void TestOrbit(Fixture& test) {
    Object& field = Hold(test, 820, 0, 0, 90);
    field.sequence_time = 10;
    field.Update();
    assert(field.parameters[1] == 150 && field.sequence == 1 && !field.sequence_time);
    field.duration = 1000;
    test.actor.skill_levels[2] = 4;
    field.sequence_time = 89;
    field.Update();
    assert(field.sequence == 1 && field.sequence_time == 90);
    field.Update();
    assert(field.sequence == 2 && !field.sequence_time && Last(test).sequence == 3);
    Object& free = Hold(test, 820, 5, 0, 150);
    free.sequence_time = 1;
    free.Update();
    assert(free.sequence == 2 && free.action_data[4] == 1);
}

void TestDust(Fixture& test) {
    Object& disc = Hold(test, 825, 0);
    disc.duration = 1;
    disc.Update();
    assert(disc.skill_index == 3 && disc.sequence == 1 && !disc.lifetime);
    Object& core = Hold(test, 826, 0);
    assert(test.pool.Active().size() == 10);
    core.sequence_time = 10;
    core.Update();
    assert(!core.lifetime && core.sequence_time == 11 && core.scale.x == 0.6f);
    Object& dust = Last(test);
    dust.duration = 1000;
    dust.sequence_time = 15;
    dust.channels.alpha = 10;
    dust.Update();
    assert(dust.lifetime == 1 && !dust.channels.alpha);
    dust.Update();
    assert(!dust.lifetime && dust.sequence_time == 16);
}

void TestStrike(Fixture& test) {
    test.actor.action = 301;
    test.actor.frame = 1;
    test.actor.hit_stop = 1;
    Object& strike = Hold(test, 848, 3);
    strike.Update();
    assert(strike.position.x == 430 && strike.position.y == 180 && !strike.sequence_time);
    test.actor.hit_stop = 0;
    strike.Update();
    assert(strike.sequence_time == 1);
    test.actor.frame = 0;
    strike.Update();
    assert(!strike.lifetime && strike.sequence_time == 1);
    test.actor.action = 305;
    Object& dash = Hold(test, 848, 10);
    dash.Update();
    assert(dash.speed.x == 23 && Near(dash.position.x, 123));
    assert(Last(test).action == 848 && Last(test).sequence == 11);
}

void TestRolling(Fixture& test) {
    Object& first = Hold(test, 850, 2);
    first.sequence_time = 89;
    first.Update();
    assert(first.rotation.z == 32 && Near(first.parameters[1], 3.96f));
    first.Update();
    assert(!first.lifetime && Last(test).sequence == 6);
    Object& second = Hold(test, 853, 1);
    second.sequence_time = 90;
    second.Update();
    assert(second.lifetime && second.rotation.z == 30 && Near(second.parameters[1], 4.3f));
    second.collision_limit = 0;
    second.Update();
    assert(!second.lifetime && Last(test).sequence == 5);
}

void TestCloudDrain(Fixture& test) {
    test.actor.sounds[53] = 71;
    test.actor.hp = kDrain * 2 + 1;
    Object& cloud = Hold(test, 852, 0);
    cloud.collision = Object::kArmoredHit;
    cloud.Update();
    assert(cloud.sequence == 4 && !cloud.sequence_time && cloud.layer == -1);
    assert(!cloud.channels.alpha && played_sound == 71);
    cloud.duration = 1000;
    cloud.Update();
    assert(test.actor.hp == kDrain + 1 && cloud.channels.alpha == 20 && !cloud.action_data[0]);
    Object& mote = Last(test);
    assert(mote.sequence == 3 && mote.linked_parent == &cloud);
    mote.duration = 1000;
    mote.action_values[0] = -181;
    mote.action_values[1] = 0;
    mote.Update();
    assert(mote.layer == 1 && mote.channels.alpha == 10);
    cloud.Update();
    assert(test.actor.hp == 1 && cloud.action_data[0] == 1 && cloud.channels.alpha == 35);
    mote.Update();
    assert(mote.channels.alpha == 5);
    cloud.Update();
    assert(test.actor.hp == 1 && cloud.channels.alpha == 30);
}

void TestCloudRing(Fixture& test) {
    test.actor.sounds[54] = 89;
    Object& cloud = Hold(test, 855, 0);
    cloud.collision = Object::kHitContact;
    cloud.sequence_time = 1;
    cloud.Update();
    assert(cloud.sequence == 4 && test.pool.Active().size() == 9);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    Object& first = *static_cast<Object*>(*++it);
    assert(first.parameters[0] == 0 && first.parameters[1] == 40);
    assert(Last(test).parameters[0] == 315 && Last(test).parameters[1] == 320);
    first.duration = 1000;
    first.sequence_time = 40;
    first.Update();
    assert(!first.lifetime && test.pool.Active().size() == 23 && Last(test).sequence == 6);
    cloud.duration = 1000;
    cloud.sequence_time = 360;
    cloud.Update();
    assert(!cloud.lifetime && played_sound == 89);
    assert(test.pool.Active().size() == 41 && Last(test).sequence == 9);
}

void TestSpellRocks(Fixture& test) {
    Object& rock = Hold(test, 856, 3);
    test.actor.hp = 0;
    rock.Update();
    assert(!rock.lifetime && test.pool.Active().size() == 5 && Last(test).sequence == 7);
    test.actor.hp = 100;
    Object& beam = Hold(test, 857, 12);
    beam.Update();
    assert(beam.scale.x == 1.5f && beam.extra_box && beam.extra_box->box.x2 == 150);
    test.actor.hp = 0;
    beam.Update();
    assert(!beam.collision_limit && beam.channels.alpha == 245);
    assert(beam.extra_box->box.x2 == 200 && Near(beam.scale.x, 1.96f));

    test.actor.hp = 100;
    Object& orbit = Hold(test, 858, 1, 0, 104);
    orbit.channels.alpha = 250;
    orbit.Update();
    assert(orbit.parameters[1] == 102 && orbit.sequence == 1 && !orbit.action_data[0]);
    orbit.Update();
    assert(orbit.action_data[0] == 1 && orbit.sequence == 2 && !orbit.sequence_time);
}

void TestGuard(Fixture& test) {
    Object& guard = Hold(test, 998, 0);
    test.actor.guard_effect_active = 1;
    test.actor.action = 154;
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 120);
    test.actor.action = 150;
    guard.Update();
    assert(guard.position.y == 154);
    test.actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160 && guard.rotation.z == 15);
    test.actor.action = 0;
    guard.Update();
    assert(guard.sequence == 1 && guard.channels.alpha == 245 && !test.actor.guard_effect_active);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kActor, 20);
    test.actor.action = 0;
    test.actor.sequence = test.actor.frame = 0;
    test.actor.sequence_time = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    g_Camera.left = 0;
    g_Camera.right = 1280;
    g_Camera.top = 960;
    check(test);
    test.pool.ClearObjects();
}

} // namespace
