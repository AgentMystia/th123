#pragma once

// The cue fixture supplies real fighters with a recording SetAction method.
void PreparePattern(CharacterEx& actor, Character& rival, short card, short step) {
    actor.opponent = &rival;
    rival.hp = actor.hp = 1;
    rival.position.x = 900;
    actor.position.x = 400;
    actor.direction = 1;
    actor.action = Character::kStoryIdle;
    actor.cards = 1;
    actor.hand.resize(1);
    actor.hand[0].id = card;
    actor.flag_868 = false;
    actor.counters[2] = 0;
    actor.counters[3] = step;
}

void TestSakuyaStoryInput() {
    Setup left(kSakuya), right(kMarisa);
    Performer<Sakuya> actor(&left);
    Performer<Marisa> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    SeedRandom(79);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.position.x = 179;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 705 && actor.story_walk_speed[0] == 6);
    assert(actor.counters[2] == 101);
    actor.position.x = 1221;
    actor.speed.x = 6;
    actor.counters[2] = 2;
    actor.StoryInput();
    assert(actor.direction == -1 && actor.action == 705);
    actor.StoryInput();
    assert(actor.action == Character::kStoryIdle && actor.counters[3] == 1);

    const int previous = g_Difficulty;
    g_Difficulty = 2;
    PreparePattern(actor, rival, 12, 1);
    actor.StoryInput();
    assert(actor.action == 740 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.counters[3] == 3 && actor.counters[2] == 15);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.action == 722 && actor.counters[3] == 1);
    g_Difficulty = previous;
}

void TestKomachiStoryInput() {
    Setup left(kKomachi), right(kReimu);
    Performer<Komachi> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 3);
    actor.position.x = 1101;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 705 && actor.direction == -1);
    assert(actor.story_walk_speed[0] == 5 && actor.counters[2] == 80);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.action == Character::kStoryIdle && actor.counters[3] == 1);

    PreparePattern(actor, rival, 0, 3);
    actor.position.x = 180;
    SeedRandom(79);
    actor.StoryInput();
    assert(actor.action == 706 && actor.story_walk_speed[1] == -4);
    assert(actor.counters[2] == 53);
    PreparePattern(actor, rival, 0, 3);
    actor.position.x = 1100;
    SeedRandom(14); // Exactly 51, one step above the backward cutoff.
    actor.StoryInput();
    assert(actor.action == 705 && actor.story_walk_speed[0] == 4);
    assert(actor.counters[2] == 85);
    PreparePattern(actor, rival, 8, 2);
    SeedRandom(50);
    actor.StoryInput();
    assert(actor.action == 732 && actor.counters[3] == 1);
    PreparePattern(actor, rival, 8, 2);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 705 && actor.story_walk_speed[0] == 4);
}

void TestUtsuhoStoryInput() {
    Setup left(kUtsuho), right(kSanae);
    Performer<Utsuho> actor(&left);
    Performer<Sanae> rival(&right);
    PreparePattern(actor, rival, 0, 0);
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 1);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 702 && actor.story_jump_speed.x == 9);
    PreparePattern(actor, rival, 8, 1);
    actor.StoryInput();
    assert(actor.action == 731 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 732 && actor.counters[3] == 2);
    PreparePattern(actor, rival, 12, 0);
    actor.StoryInput();
    assert(actor.action == 740 && actor.counters[2] == 60 && actor.counters[3] == 1);
}

void TestSanaeStoryInput() {
    Setup left(kSanae), right(kReimu);
    Performer<Sanae> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 0);
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[3] == 3);
    actor.action = Character::kStoryIdle;
    SeedRandom(79); // Exactly 50 selects the second attack here.
    actor.StoryInput();
    assert(actor.counters[3] == 2);

    const int previous = g_Difficulty;
    g_Difficulty = 3;
    SeedRandom(123);
    actor.StoryInput();
    // The first draw initializes the timer. Hardest difficulty replaces
    // that value using the next draw, even when both attacks are legal.
    assert(actor.action == 711 && actor.counters[2] == 124 && actor.counters[3] == 3);
    assert(RandomU32() == 1228959102U);
    g_Difficulty = 0;
    PreparePattern(actor, rival, 0, 1);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[2] == 227);
    g_Difficulty = previous;

    PreparePattern(actor, rival, 4, 0);
    SeedRandom(79); // The second card group uses a strict greater-than test.
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[2] == 600 && actor.counters[3] == 1);
    actor.action = Character::kStoryIdle;
    actor.counters[2] = 1;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 721 && actor.counters[2] == 725 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.position.x = 640;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == -8);
    assert(actor.story_jump_gravity == 0.5f && actor.counters[3] == 1);
}

void TestMarisaStoryInput() {
    Setup left(kMarisa), right(kReimu);
    Performer<Marisa> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 0);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[2] == 600 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == 13);
    assert(actor.story_jump_speed.y == 13.5f && actor.story_jump_gravity == 0.75f);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[2] == 598 && actor.counters[3] == 2);

    PreparePattern(actor, rival, 4, 1);
    rival.position.x = 700;
    SeedRandom(79);
    actor.StoryInput();
    assert(actor.action == 721 && actor.counters[2] == 330);
    assert(RandomU32() == 2010334282U);
    PreparePattern(actor, rival, 4, 1);
    rival.position.x = 701;
    SeedRandom(79);
    actor.StoryInput();
    assert(actor.action == 720 && actor.counters[2] == 330);
    assert(RandomU32() == 2010334282U);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == 5);
    assert(actor.story_jump_speed.y == 8.5f && actor.story_jump_gravity == 0.25f);
}

void TestYuyukoStoryInput() {
    Setup left(kYuyuko), right(kYoumu);
    Performer<Yuyuko> actor(&left);
    Performer<Youmu> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    actor.position.x = 319;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == 8);
    assert(actor.story_jump_speed.y == 14 && actor.story_jump_gravity == 0.3f);
    PreparePattern(actor, rival, 0, 1);
    actor.position.x = 320;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == -1);
    assert(actor.story_jump_speed.y == 12);

    // Only the middle band consumes a roll for the direction.
    const int positions[] = {319, 320, 960, 961};
    const short actions[] = {725, 726, 726, 725};
    for (int edge = 0; edge < 4; ++edge) {
        PreparePattern(actor, rival, 4, 2);
        actor.position.x = static_cast<float>(positions[edge]);
        SeedRandom(123);
        actor.StoryInput();
        assert(actor.action == actions[edge] && actor.counters[3] == 1);
        assert(RandomU32() == (edge == 1 || edge == 2 ? 3062119789U : 2991312382U));
    }

    PreparePattern(actor, rival, 8, 1);
    actor.action = 731;
    actor.sequence = 2;
    actor.sounds[13] = 88;
    const int limits[] = {1, 3, 4, 6};
    const int saved = g_Difficulty;
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        actor.unknown_890[0] = 2;
        actor.unknown_890[1] = 100;
        actor.unknown_890[2] = limits[i] - 1;
        std::list<CharacterObject*>& objects = actor.objects->Active();
        size_t before = objects.size();
        actor.StoryInput();
        assert(objects.size() == before && actor.unknown_890[1] == 99);
        SeedRandom(123);
        played_sound = 0;
        actor.StoryInput();
        assert(objects.size() == before + 12 && played_sound == 88);
        assert(actor.unknown_890[2] == limits[i]);
        if (!i) {
            int angle = 0;
            for (std::list<CharacterObject*>::iterator it = objects.begin();
                 it != objects.end(); ++it) {
                CharacterObject* object = *it;
                assert(object->action == 920);
                assert(object->position.x == 797 && object->position.y == 385);
                assert(object->parameters[0] == angle && object->parameters[1] == 678);
                assert(!object->parameters[2]);
                angle += 30;
            }
        }
        actor.unknown_890[0] = -29;
        actor.StoryInput();
        assert(!actor.unknown_890[2] && actor.unknown_890[0] == 180);
        assert(objects.size() == before + 12);
    }
    g_Difficulty = saved;
}

void TestUdongeStoryInput() {
    Setup left(kUdonge), right(kMarisa);
    Performer<Udonge> actor(&left);
    Performer<Marisa> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == 10);
    assert(actor.story_jump_speed.y == 10 && actor.story_jump_gravity == 0.3f);
    PreparePattern(actor, rival, 4, 1);
    actor.sounds[2] = 42;
    actor.action = 721;
    actor.counters[4] = 1;
    actor.StoryInput();
    assert(actor.objects->Active().empty() && actor.counters[4] == 2);
    SeedRandom(123);
    played_sound = 0;
    actor.StoryInput();
    assert(actor.objects->Active().size() == 1 && played_sound == 42);
    CharacterObject* object = actor.objects->Active().front();
    assert(object->action == 910 && object->parameters[2] == 4);
    assert(object->parameters[0] == 103 && object->parameters[1] == 8);
    assert(object->position.x > 816 && object->position.x < 819);
    assert(object->position.y < -125 && object->position.y > -130);
    actor.action = Character::kStoryIdle;
    actor.position.x = 179;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 705 && actor.story_walk_speed[0] == 6);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.action == Character::kStoryIdle && actor.counters[3] == 3);
}

void TestSuwakoStoryInput() {
    Setup left(kSuwako), right(kReimu);
    Performer<Suwako> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 0);
    actor.counters[5] = 33;
    actor.StoryInput();
    assert(actor.action == 770 && !actor.counters[5] && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 1);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 702 && actor.story_jump_speed.x == 9 && actor.counters[3] == 2);

    for (short group = 1; group <= 3; ++group) {
        PreparePattern(actor, rival, group * 4, 1);
        actor.StoryInput();
        assert(actor.action == 710 + group * 10 && actor.counters[2] == 60);
        assert(actor.counters[3] == (group == 2 ? 2 : 1));
    }

    PreparePattern(actor, rival, 16, 0);
    actor.StoryInput();
    assert(actor.action == 773 && actor.counters[3] == 1);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 759);
    actor.owner = &actor;
    actor.max_hp = 100;
    actor.hp = 76;
    actor.unknown_888 = 1;
    actor.StoryInput();
    assert(actor.objects->Active().empty());
    actor.hp = 75;
    actor.unknown_888 = 0;
    actor.StoryInput();
    assert(actor.objects->Active().empty());
    actor.unknown_888 = 1;

    const int saved = g_Difficulty;
    const int delays[] = {600, 360, 270, 180};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        actor.counters[2] = 1;
        actor.StoryInput();
        assert(actor.counters[2] == delays[level]);
        assert(actor.objects->Active().size() == level + 1);
        CharacterObject* object = actor.objects->Active().back();
        assert(object->action == 941 && object->position.x == 900 && object->position.y == -200);
        assert(!object->parameters[0] && !object->parameters[1] && object->parameters[2] == 3);
    }

    actor.action = 751;
    actor.hp = 50;
    actor.counters[2] = 2;
    actor.StoryInput();
    assert(actor.counters[2] == 1 && actor.objects->Active().size() == 4);
    actor.StoryInput();
    assert(actor.counters[2] == 118 && actor.objects->Active().size() == 5);
    actor.hp = 25;
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[2] == 59 && actor.objects->Active().size() == 6);
    g_Difficulty = saved;
}

void TestPatchouliStoryInput() {
    Setup left(kPatchouli), right(kMarisa);
    Performer<Patchouli> actor(&left);
    Performer<Marisa> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.counters[3] == 1);
    assert(actor.story_jump_speed.x == 10 && actor.story_jump_speed.y == 10.5f);

    PreparePattern(actor, rival, 12, 0);
    actor.action_data[0] = actor.action_data[1] = 2;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[3] == 2 && actor.counters[2] == 600);
    assert(!actor.action_data[0] && !actor.action_data[1]);
    PreparePattern(actor, rival, 12, 1);
    actor.StoryInput();
    assert(actor.action == 740 && actor.counters[3] == 2);
    const int saved = g_Difficulty;
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        actor.counters[5] = 1;
        actor.action_data[1] = 0;
        actor.StoryInput();
        assert(actor.counters[5] == 420 - level * 40);
        assert(actor.counters[4] == 60);
        assert(actor.action_data[0] == 1 && actor.action_data[1] == 1);
        actor.counters[4] = 1;
        actor.StoryInput();
        assert(!actor.action_data[0] && actor.action_data[1] == 1);
        actor.counters[5] = 1;
        actor.StoryInput();
        assert(actor.action_data[0] == 2 && actor.action_data[1] == 2);
        actor.counters[5] = 1;
        actor.StoryInput();
        assert(actor.action_data[0] == 1 && actor.action_data[1] == 1);
    }

    PreparePattern(actor, rival, 16, 1);
    actor.action = 751;
    actor.unknown_888 = 0;
    actor.hp = 75;
    actor.max_hp = 100;
    actor.StoryInput();
    assert(actor.objects->Active().size() == 1 && actor.counters[2] == 180);
    assert(actor.objects->Active().front()->action == 941);
    g_Difficulty = saved;
}
