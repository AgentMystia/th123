#pragma once

namespace NamazuObjects {

typedef CharacterObjectManager<Namazu, NamazuObject> Manager;

NamazuObject& Spawn(Namazu& actor, short action, int sequence, float angle = 0) {
    float args[] = {angle, 10, static_cast<float>(sequence)};
    return CreateAtTestPoint<NamazuObject>(actor, action, args);
}

void TestFan(Namazu& actor, Manager& pool) {
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[4] = static_cast<char>(level);
        NamazuObject& source = Spawn(actor, 811, 14, 15);
        int count = 3 + level / 2;
        assert(source.action_data[4] == count && pool.Active().size() == 1 + count * 2);
        std::list<CharacterObject*>::iterator it = pool.Active().begin();
        assert(*it == &source);
        for (int i = 0; i < count; ++i) {
            NamazuObject& piece = *static_cast<NamazuObject*>(*++it);
            assert(piece.linked_parent == &source && piece.sequence == i % 4);
            assert(piece.parameters[0] == 15 * i - 15 && piece.parameters[1] == 20);
            NamazuObject& overlay = *static_cast<NamazuObject*>(*++it);
            assert(overlay.linked_parent == &piece && overlay.sequence == i % 4 + 8);
            assert(overlay.scale.x == 0 && overlay.scale.y == 2);
            assert(overlay.action_values[0] == 100 && overlay.action_values[1] == 60);
        }
        pool.ClearObjects();
    }
}

void TestPairedLayers(Namazu& actor, Manager& pool, short action) {
    g_CommonCharacterPatterns[action][13].loop = true;
    NamazuObject& source = Spawn(actor, action, 12);
    assert(source.speed.x == 10 && source.speed.y == 0);
    assert(pool.Active().size() == (action == 816 ? 3 : 15));
    std::list<CharacterObject*>::reverse_iterator it = pool.Active().rbegin();
    CharacterObject& front = **it;
    assert(front.sequence == (action == 816 ? 14 : 15));
    assert(front.parameters[1] == 0.5f && front.layer == 1);
    CharacterObject& flash = **++it;
    assert(flash.sequence == 13 && flash.parameters[0] == 0 && flash.parameters[2] == 13);
    assert(flash.layer == (action == 816 ? 1 : -1));
    assert(flash.pattern->loop);
    for (int i = 0; i < 50; ++i) {
        assert(!flash.Advance() && flash.sequence == 13);
    }
    if (action == 857) {
        for (int i = 0; i < 6; ++i) {
            NamazuObject& overlay = *static_cast<NamazuObject*>(*++it);
            CharacterObject& rock = **++it;
            assert(overlay.action == 816 && overlay.sequence == 8 && overlay.linked_parent == &rock);
            assert(rock.action == 857 && rock.sequence == 0 && rock.layer == -1);
            assert(rock.parameters[0] >= -10 && rock.parameters[0] < 10);
            assert(rock.parameters[1] >= 10 && rock.parameters[1] < 30);
        }
    }
    assert(*++it == &source);
    pool.ClearObjects();
}

void TestStory(Namazu& actor, Manager& pool) {
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        NamazuObject& rock = Spawn(actor, 930, 0);
        assert(rock.collision_limit == 1 && rock.speed.x == 10);
        assert(rock.action_data[1] == (i != 0));
        assert(rock.action_data[2] == (i ? i * 5 : 15));
        assert(rock.action_values[1] == rock.action_data[2] * 2);
    }
    pool.ClearObjects();
    for (int i = 1; i < 3; ++i) {
        NamazuObject& group = Spawn(actor, 910, i);
        assert(pool.Active().size() == (i == 1 ? 14 : 12));
        assert(group.collision_limit == (i == 2));
        CharacterObject* shard = pool.Active().back();
        assert(shard->sequence == 3 && shard->speed.y > 0);
        assert(shard->position.x >= (i == 1 ? -50 : 70));
        assert(shard->position.x < (i == 1 ? 250 : 130));
        pool.ClearObjects();
    }
}

void Run() {
    ObjectFixture<Namazu, NamazuObject> test(kNamazu, 17);
    TestFan(test.actor, test.pool);
    TestPairedLayers(test.actor, test.pool, 816);
    TestPairedLayers(test.actor, test.pool, 857);
    TestStory(test.actor, test.pool);
    NamazuObject& orbit = Spawn(test.actor, 858, 1);
    assert(orbit.position.x == 90 && orbit.position.y == 60);
    NamazuObject& rock = Spawn(test.actor, 850, 1);
    assert(rock.rotation.z == 30 && rock.parameters[0] == 30);
    assert(test.pool.Active().back()->sequence == 9);
    test.pool.ClearObjects();
}

} // namespace NamazuObjects
