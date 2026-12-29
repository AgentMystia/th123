#pragma once

namespace AliceObjects {

typedef CharacterObjectManager<Alice, AliceObject> Manager;

AliceObject& Spawn(Alice& actor, short action, int sequence, float angle = 0) {
    float args[] = {angle, 8, static_cast<float>(sequence), 0};
    return CreateAtTestPoint<AliceObject>(actor, action, args);
}

void TestThreads(Alice& actor, Manager& pool) {
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[0] = actor.skill_levels[3] = static_cast<char>(level);
        AliceObject& root = Spawn(actor, level % 2 ? 825 : 810, 0);
        assert(root.collision_limit == 4 + level / 2);
        assert(root.linked_children.size() == 1);
        AliceObject& thread = *root.linked_children.front();
        assert(thread.action == 810 && thread.sequence == 4);
        assert(thread.linked_parent == &root && thread.scale.x == 0);
        pool.ClearObjects();
    }
    AliceObject& source = Spawn(actor, 802, 0);
    assert(source.speed.x == 40 && source.speed.y == 10);
    float args[] = {0, 0, 6};
    actor.position.x = 150;
    actor.position.y = -20;
    AliceObject* thread = static_cast<AliceObject*>(
        source.SpawnChild(803, 85, 80, -1, 1, args, 3));
    assert(thread->rotation.z == 0 && thread->action_values[0] == 225);
    assert(thread->action_values[1] == 400 && thread->action_values[2] == 25);
    assert(thread->scale.x == 25.0f / 256);
    AliceObject& free = Spawn(actor, 803, 6);
    assert(!free.linked_parent && free.action_values[2] == 0);
    pool.ClearObjects();
}

void TestCircles(Alice& actor, Manager& pool) {
    const int sequences[] = {8, 16, 26};
    for (int n = 0; n < 3; ++n) {
        AliceObject& source = Spawn(actor, 849, sequences[n]);
        int count = n == 2 ? 8 : 6;
        assert(source.linked_children.size() == count);
        assert(pool.Active().size() == count * 2 + 1);
        int angle = 30;
        std::list<AliceObject*>::iterator it = source.linked_children.begin();
        for (; it != source.linked_children.end(); ++it) {
            AliceObject& child = **it;
            assert(child.sequence == (n == 1 ? 14 : 6));
            assert(child.layer == (angle <= 90 || angle >= 270 ? -1 : 1));
            assert(child.parameters[0] == angle);
            if (n != 1) {
                assert(child.parameters[3] == (n == 2 ? 1.25f : 1));
            }
            assert(child.linked_children.size() == 1);
            assert(child.linked_children.front()->sequence == 10);
            angle += 360 / count;
        }
        pool.ClearObjects();
    }
}

void TestWaves(Alice& actor, Manager& pool) {
    const int counts[] = {8, 12, 15, 18};
    for (int i = 0; i < 4; ++i) {
        actor.wave_doll_count = 0;
        g_Difficulty = i;
        AliceObject& wave = Spawn(actor, 910, 9);
        assert(wave.linked_children.size() == counts[i] && actor.wave_doll_count == counts[i]);
        AliceObject& child = *wave.linked_children.front();
        assert(child.sequence == 0 && child.layer == -1);
        assert(child.action_values[0] == 15 + 2.5f * i && child.action_values[1] == 15);
        assert(wave.linked_children.back()->parameters[0] == 360 - 360 / counts[i]);
        assert(Spawn(actor, 920, 4).action_data[1] == (i + 1) * 15);
        assert(pool.Active().back()->sequence == 5 && pool.Active().back()->layer == -1);
        pool.ClearObjects();
    }
    actor.sounds[25] = 44;
    AliceObject& flash = Spawn(actor, 942, 0);
    assert(played_sound == 44 && pool.Active().size() == 8);
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    assert(*it == &flash && (*++it)->scale.x == flash.scale.x);
    while (++it != pool.Active().end()) {
        assert((*it)->sequence == 2 && (*it)->parameters[0] < 360);
        assert((*it)->parameters[1] >= 10 && (*it)->parameters[1] < 16);
    }
    pool.ClearObjects();
}

// Exercise both movement helpers without advancing a complete action.
class MovingDoll : public AliceObject {
public:
    using AliceObject::UpdateThread;
    using AliceObject::ReturnToOwner;
};

void TestMotion(Alice& actor, Manager& pool) {
    actor.position.x = 100;
    actor.position.y = 60;
    AliceObject& doll = Spawn(actor, 802, 0);
    doll.position.x = 356;
    doll.position.y = 160;
    doll.sequence = 3;

    MovingDoll thread;
    thread.fighter = &actor;
    thread.direction = 1;
    thread.lifetime = 1;
    thread.Attach(&doll);
    bool done = thread.UpdateThread(5);
    assert(!done && thread.lifetime == 1);
    assert(thread.position.x == 100 && thread.position.y == 160);
    assert(thread.scale.x == 1 && thread.rotation.z == 0);
    thread.direction = -1;
    done = thread.UpdateThread(3);
    assert(done && !thread.lifetime && thread.rotation.z == 180);

    doll.SetTrail(992, 20, 10, 1, kBlendAdd);
    assert(doll.trail);
    doll.ClearTrail();
    assert(!doll.trail);
    doll.ClearTrail();
    assert(!doll.trail);
    pool.ClearObjects();
    assert(!thread.linked_parent);
    thread.lifetime = 1;
    done = thread.UpdateThread(5);
    assert(done && !thread.lifetime);

    MovingDoll moving;
    moving.fighter = &actor;
    moving.lifetime = 1;
    moving.position.x = 120;
    moving.position.y = 160;
    moving.action_values[0] = 17;
    done = moving.ReturnToOwner();
    assert(!done && moving.lifetime == 1 && moving.direction == -1);
    assert(moving.action_values[0] == 19 && moving.speed.x == -19);
    moving.position.x = 81;
    moving.position.y = 180;
    done = moving.ReturnToOwner();
    assert(!done && moving.lifetime == 1 && moving.direction == 1);
    assert(moving.action_values[0] == 20);
    moving.position.y = 179;
    done = moving.ReturnToOwner();
    assert(done && !moving.lifetime);
}

void Run() {
    ObjectFixture<Alice, AliceObject> test(kAlice, 38);
    TestThreads(test.actor, test.pool);
    TestCircles(test.actor, test.pool);
    TestWaves(test.actor, test.pool);
    TestMotion(test.actor, test.pool);
}

} // namespace AliceObjects
