#pragma once

namespace RemiliaObjects {

typedef CharacterObjectManager<Remilia, RemiliaObject> Manager;

RemiliaObject& Spawn(Remilia& actor, short action, int sequence, float extra = 0) {
    float args[] = {0, 4, static_cast<float>(sequence), 0, extra};
    return CreateAtTestPoint<RemiliaObject>(actor, action, args);
}

void TestChildren(Remilia& actor, Manager& pool) {
    RemiliaObject& parent = Spawn(actor, 800, 0);
    assert(parent.sequence == 0 && parent.speed.x == 4 && parent.speed.y == 0);
    assert(parent.collision_limit == 1 && parent.linked_children.size() == 1);
    assert(parent.trail && parent.trail->owner == &parent);
    assert(parent.trail->texture == g_CardBannerTexture && parent.trail->max_samples == 5);
    RemiliaObject* child = parent.linked_children.front();
    assert(child->sequence == 1 && child->duration == 2 && !child->trail);
    assert(child->linked_parent == &parent && child->layer == -1);
    assert(child->position.x == 100 && child->position.y == 60);
    assert(child->direction == -1 && child->parameters[2] == 1);
    pool.ClearObjects();
    assert(pool.Active().empty());

    RemiliaObject& second = Spawn(actor, 854, 2);
    assert(second.collision_limit == 5 && second.linked_children.size() == 1);
    child = second.linked_children.front();
    assert(child->sequence == 6 && child->duration == 7 && child->layer == 1);
    assert(child->linked_parent == &second && child->linked_children.empty());
    pool.ClearObjects();
}

void TestVariants(Remilia& actor, Manager& pool) {
    RemiliaObject& trail = Spawn(actor, 801, 2);
    assert(trail.trail && trail.trail->radius == 20 && trail.trail->max_samples == 20);
    assert(trail.collision_limit == 7 && trail.speed.x == 4);
    assert(Spawn(actor, 816, 4).collision_limit == 1);
    assert(Spawn(actor, 816, 5, 0).collision_limit == 0);
    assert(Spawn(actor, 816, 5, 1).collision_limit == 1);
    assert(Spawn(actor, 816, 6, -1).collision_limit == 1);
    assert(Spawn(actor, 816, 7, 1).collision_limit == 0);

    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[11] = static_cast<char>(level);
        RemiliaObject& arc = Spawn(actor, 827, 5);
        assert(arc.skill_index == 11 && arc.speed.x == 4);
        assert(arc.collision_limit == (level < 2 ? 3 : level == 2 ? 4 : 5));
    }

    RemiliaObject& masked = Spawn(actor, 853, 6);
    assert(masked.ignore_time_stop == 1 && masked.collision_limit == 1);
    assert(masked.speed.y == 30 && masked.mask);
    assert(masked.mask->scale.x == 10 && masked.mask->scale.y == 10);
    assert(masked.mask->position.x == 100 && masked.mask->position.y == 60);
    assert(masked.mask->direction == -1);
    assert(Spawn(actor, 855, 2).rotation.z == -120);
    assert(Spawn(actor, 856, 2).rotation.z == -60);
    assert(Spawn(actor, 858, 0).channels.alpha == 0);
    assert(Spawn(actor, 901, 6).rotation.x == 85);
    assert(Spawn(actor, 903, 7).channels.alpha == 0);
    assert(Spawn(actor, 1010, 2).sequence == 2);
    pool.ClearObjects();
}

void TestRotation(Remilia& actor, Manager& pool) {
    for (unsigned int seed = 0; seed < 16; ++seed) {
        SeedRandom(seed);
        const float z = static_cast<float>(RandomRange(360));
        const float x = -static_cast<float>(RandomRange(20) + 50);
        const float y = RandomRange(100) < 50 ? 180.0f : 0.0f;
        const float scale = RandomRange(40) * 0.01f + 0.8f;
        const unsigned int next = RandomU32();
        SeedRandom(seed);
        RemiliaObject& tilted = Spawn(actor, seed % 2 ? 826 : 901, 3);
        assert(tilted.rotation.x == x && tilted.rotation.y == y && tilted.rotation.z == z);
        assert(tilted.scale.x == tilted.scale.y && fabs(tilted.scale.x - scale) < 0.0001f);
        assert(RandomU32() == next);
    }
    pool.ClearObjects();
}

void TestMovement(Remilia& actor, Manager& pool) {
    actor.hp = 500;
    actor.action = 500;
    actor.time_stop = 0;
    RemiliaObject& shot = Spawn(actor, 800, 0);
    shot.duration = 40;
    RemiliaObject* image = shot.linked_children.front();
    pool.Update();
    assert(shot.position.x == 96 && shot.position.y == 60 && shot.frame_time == 1);
    assert(image->position.x == 92 && image->speed.x == 4 && image->frame_time == 1);
    shot.frame_time = 25;
    shot.Update();
    assert(!shot.lifetime && pool.Active().size() == 8);
    assert(pool.Active().back()->sequence == 3);
    pool.ClearObjects();

    actor.action = 525;
    actor.sequence = 1;
    actor.position.x = 100;
    actor.position.y = 60;
    actor.skill_levels[5] = 4;
    RemiliaObject& link = Spawn(actor, 816, 1);
    link.sequence_time = 1;
    link.Update();
    assert(pool.Active().size() == 3);
    assert(fabs(link.action_values[2]) == 30);
    CharacterObject* spark = pool.Active().back();
    assert(spark->sequence == 3 && spark->position.x == 72 && spark->position.y == 60);
    assert(spark->parameters[0] == link.action_values[2] && spark->parameters[3] == 1);
    pool.ClearObjects();

    actor.action = 607;
    actor.sequence = 0;
    RemiliaObject& last = Spawn(actor, 857, 1);
    last.sequence_time = 1;
    last.collision = RemiliaObject::kClashCanceled;
    last.parameters[3] = 46;
    last.Update();
    assert(last.lifetime && pool.Active().size() == 1);
    actor.sounds[17] = 38;
    last.sequence_time = 30;
    last.Update();
    assert(!last.lifetime && pool.Active().back()->sequence == 4 && played_sound == 38);
    pool.ClearObjects();

    RemiliaObject& moving = Spawn(actor, 902, 0);
    moving.duration = 200;
    moving.Tick();
    assert(moving.position.x == 95.75f && moving.trail && moving.trail->radius == 20);
    assert(moving.parameters[1] == 4.25f && moving.sequence_time == 1);
    moving.sequence_time = 120;
    moving.Update();
    assert(!moving.lifetime && pool.Active().back()->sequence == 4);
    pool.ClearObjects();

    actor.action = 741;
    actor.action_data[0] = 2;
    RemiliaObject& beam = Spawn(actor, 903, 0);
    beam.duration = 20;
    beam.Update();
    assert(beam.action_data[0] == 1 && beam.channels.alpha == 250);
    assert(beam.position.x == actor.position.x && beam.position.y == actor.position.y + 230);
    assert(pool.Active().size() == 2 && pool.Active().back()->sequence == 1);
    pool.ClearObjects();
}

void TestAttachments(Remilia& actor, Manager& pool) {
    actor.position.x = 320;
    actor.position.y = 85;
    actor.direction = 1;
    actor.action = 505;
    actor.sequence = 0;
    RemiliaObject& aura = Spawn(actor, 811, 0);
    aura.Update();
    assert(aura.position.x == 320 && aura.position.y == 85 && aura.direction == 1);
    assert(aura.sequence == 1 && !aura.lifetime);

    actor.action = 506;
    actor.sequence = 1;
    RemiliaObject& second = Spawn(actor, 811, 1);
    second.Update();
    assert(second.sequence == 1 && second.frame_time == 1 && second.lifetime);
    second.Update();
    assert(second.sequence == 2 && !second.lifetime);
    pool.ClearObjects();

    actor.action = 154;
    actor.guard_effect_active = 1;
    RemiliaObject& guard = Spawn(actor, 998, 0);
    guard.Update();
    assert(guard.position.x == 375 && guard.position.y == 140 && actor.guard_effect_active);
    guard.SetSequence(10);
    guard.frame_time = guard.duration - 1;
    guard.Update();
    assert(!guard.lifetime && !actor.guard_effect_active);
    pool.ClearObjects();
}

void TestDelayedShot(Remilia& actor, Manager& pool) {
    actor.action = 520;
    actor.sounds[1] = 62;
    RemiliaObject& shot = Spawn(actor, 815, 0);
    shot.parameters[3] = 1;
    shot.duration = 8;
    shot.Update();
    assert(shot.position.x == 96.5f && shot.position.y == 60 && shot.speed.x == 14);
    assert(shot.action_values[4] == 9.5f && shot.scale.x == 0 && shot.scale.y == 0);
    shot.Update();
    assert(!shot.lifetime && played_sound == 62 && pool.Active().size() == 4);
    std::list<CharacterObject*>::const_iterator it = pool.Active().begin();
    for (int i = 1; i <= 3; ++i) {
        CharacterObject* part = *++it;
        assert(part->sequence == i && part->parameters[1] == 15);
        assert(part->position.x == 96.5f && part->position.y == 60);
    }
    pool.ClearObjects();
}

void TestDissolve(Remilia& actor, Manager& pool) {
    actor.action = 711;
    actor.sequence = 2;
    actor.position.x = 200;
    actor.position.y = 300;
    RemiliaObject& chain = Spawn(actor, 900, 0);
    chain.duration = 20;
    chain.Update();
    assert(chain.position.x == 200 && chain.position.y == 500);
    actor.sequence = 3;
    chain.channels.alpha = 30;
    chain.Update();
    assert(chain.channels.alpha == 0 && chain.lifetime && chain.sequence_time == 2);
    chain.Update();
    assert(!chain.lifetime && chain.sequence_time == 2);
    pool.ClearObjects();

    for (short id = 855; id <= 856; ++id) {
        for (int mode = 0; mode <= 1; ++mode) {
            RemiliaObject& flash = Spawn(actor, id, mode);
            flash.duration = 12;
            flash.channels.alpha = 10;
            flash.Update();
            assert(flash.channels.alpha == 0 && flash.lifetime && flash.sequence_time == 1);
            flash.Update();
            assert(!flash.lifetime && flash.sequence_time == 1);
        }
    }
    pool.ClearObjects();
}

void TestDrainAura(Remilia& actor, Manager& pool) {
    actor.drain_time = 1;
    actor.position.x = 400;
    actor.position.y = 50;
    RemiliaObject& aura = Spawn(actor, 858, 0);
    aura.duration = 100;
    aura.Update();
    assert(aura.channels.alpha == 10 && !aura.action_data[0]);
    assert(aura.position.x == 400 && aura.position.y == 50);

    // The last tick still follows the fighter. The next one starts fading.
    actor.drain_time = 0;
    actor.position.x = 420;
    actor.position.y = 80;
    aura.channels.alpha = 246;
    aura.Update();
    assert(aura.channels.alpha == 255 && aura.action_data[0] == 1);
    actor.position.x = 500;
    for (int step = 1; step <= 51; ++step) {
        aura.Update();
        assert(aura.lifetime && aura.channels.alpha == 255 - step * 5);
        assert(aura.position.x == 420 && aura.position.y == 80);
    }
    aura.Update();
    assert(!aura.lifetime && aura.sequence_time == 53);
    pool.ClearObjects();
}

void TestArcAfterimage(Remilia& actor, Manager& pool) {
    // Actions 530 and 531 pass four values, but the afterimage gets a fresh
    // three-value array. Give the fourth slot a defined, distinctive value.
    actor.action = 530;
    float args[] = {0, 42, 0, 17};
    RemiliaObject& shot = CreateAtTestPoint<RemiliaObject>(actor, 817, args);
    shot.duration = 10;
    shot.Update();
    assert(shot.position.x == 58 && shot.position.y == 60);
    assert(shot.parameters[3] == 17 && pool.Active().size() == 2);
    const CharacterObject& image = *pool.Active().back();
    assert(image.action == 817 && image.sequence == 2);
    assert(image.position.x == 100 && image.position.y == 60);
    assert(!image.parameters[0] && !image.parameters[1] && image.parameters[2] == 2);
    shot.Update();
    assert(shot.position.x == 16 && pool.Active().size() == 2);
    shot.Update();
    assert(shot.position.x == -26 && pool.Active().size() == 3);
    assert(pool.Active().back()->position.x == 16);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Remilia, RemiliaObject> test(kRemilia, 11);
    TestChildren(test.actor, test.pool);
    TestVariants(test.actor, test.pool);
    TestRotation(test.actor, test.pool);
    TestMovement(test.actor, test.pool);
    TestAttachments(test.actor, test.pool);
    TestDelayedShot(test.actor, test.pool);
    TestDissolve(test.actor, test.pool);
    TestDrainAura(test.actor, test.pool);
    TestArcAfterimage(test.actor, test.pool);
}

} // namespace RemiliaObjects
