#pragma once

namespace IkuObjects {

typedef CharacterObjectManager<Iku, IkuObject> Manager;

IkuObject& Spawn(Iku& actor, short action, int sequence, float angle = 0) {
    float args[] = {angle, 4, static_cast<float>(sequence), 0};
    return CreateAtTestPoint<IkuObject>(actor, action, args);
}

void TestContact(Iku& actor, Manager& pool) {
    CharacterFrameData& frame = g_CommonCharacterPatterns[822]->next->frames[0];
    frame.x = 7;
    frame.y = 9;
    IkuObject& parent = Spawn(actor, 822, 1, 10);
    assert(parent.linked_children.size() == 1 && parent.children.size() == 1);
    IkuObject& child = *parent.linked_children.front();
    assert(child.linked_parent == &parent && child.parent == &parent);
    assert(parent.children.front() == &child);
    assert(child.rotation.z == 190 && child.parameters[3] == 180);
    assert(parent.collision_limit == 99 && child.collision_limit == 99);
    parent.snapshot.collision_limit = 5;
    child.snapshot.collision_limit = 3;
    child.RegisterCollision(AttackObject::kBlocked);
    assert(child.collision == AttackObject::kBlocked && parent.collision == child.collision);
    assert(parent.collision_limit == 4 && child.collision_limit == 2);
    pool.ClearObjects();
}

void TestRing(Iku& actor, Manager& pool) {
    for (int level = 3; level <= 4; ++level) {
        actor.skill_levels[9] = static_cast<char>(level);
        SeedRandom(37);
        const unsigned int start = RandomRange(360);
        const unsigned int phase = RandomRange(360);
        for (int i = 0; i < 12; ++i) {
            RandomRange(20);
            RandomRange(10);
        }
        const unsigned int next = RandomU32();

        SeedRandom(37);
        IkuObject& root = Spawn(actor, 821, 0);
        assert(root.skill_index == 9 && root.linked_children.empty());
        assert(pool.Active().size() == (level == 4 ? 15 : 14));
        std::list<CharacterObject*>::iterator it = pool.Active().begin();
        assert(*it++ == &root);
        assert((*it++)->rotation.z == start);
        for (int i = 0; i < 12; ++i, ++it) {
            IkuObject& part = *static_cast<IkuObject*>(*it);
            assert(part.sequence == 2 && part.parameters[3] == phase);
            assert(part.rotation.z >= i * 30 && part.rotation.z < i * 30 + 20);
            assert(part.parameters[0] == part.transformed_angle);
            assert(part.parameters[1] == part.transformed_length);
            assert(part.transformed_length >= 4 && part.transformed_length <= 27);
        }
        if (level == 4) {
            assert((*it++)->sequence == 6);
        }
        assert(it == pool.Active().end() && RandomU32() == next);
        pool.ClearObjects();
    }
}

void TestLayers(Iku& actor, Manager& pool) {
    g_GroundHeight[100] = 13;
    for (int i = 0; i < 2; ++i) {
        IkuObject& origin = Spawn(actor, i ? 859 : 920, 2);
        assert(origin.collision_limit == 1 && origin.linked_children.size() == 4);
        const int sequence[] = {3, 5, 6, 9};
        const int layer[] = {-1, 1, 1, -1};
        std::list<IkuObject*>::iterator it = origin.linked_children.begin();
        for (int j = 0; j < 4; ++j, ++it) {
            IkuObject& part = **it;
            assert(part.sequence == sequence[j] && part.layer == layer[j]);
            assert(part.position.x == 100 && part.position.y == (j == 0 ? 13 : 60));
            assert(part.linked_parent == &origin && !part.parent);
        }
        assert(origin.linked_children.front()->channels.alpha == 0);
        pool.ClearObjects();
    }
    g_GroundHeight[100] = 0;
}

void TestStory(Iku& actor, Manager& pool) {
    IkuObject& first = Spawn(actor, 930, 0, -30);
    IkuObject& second = Spawn(actor, 930, 2, -30);
    assert(first.rotation.z == -30 && second.rotation.z == 60);
    assert(first.collision_limit == 1 && second.collision_limit == 1);
    assert(second.scale.x == 15 && second.scale.y == 0);

    IkuObject& pair = Spawn(actor, 900, 2);
    assert(pair.linked_children.size() == 2);
    assert(pair.linked_children.front()->parameters[1] == 1);
    assert(pair.linked_children.back()->parameters[1] == -1);
    IkuObject& bolt = Spawn(actor, 801, 3);
    IkuObject* tail = bolt.linked_children.front();
    assert(tail->sequence == 4 && tail->trail && tail->trail->radius == 32);
    assert(tail->trail->max_samples == 30 && tail->action_data[0] == 255);
    assert(Spawn(actor, 995, 1).screen_space);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Iku, IkuObject> test(kIku, 10);
    TestContact(test.actor, test.pool);
    TestRing(test.actor, test.pool);
    TestLayers(test.actor, test.pool);
    TestStory(test.actor, test.pool);
}

} // namespace IkuObjects
