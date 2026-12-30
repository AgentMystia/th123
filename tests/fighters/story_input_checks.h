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
        actor.state[Yuyuko::kRingTimer] = 2;
        actor.state[Yuyuko::kSecondTimer] = 100;
        actor.state[Yuyuko::kRingCount] = limits[i] - 1;
        std::list<CharacterObject*>& objects = actor.objects->Active();
        size_t before = objects.size();
        actor.StoryInput();
        assert(objects.size() == before && actor.state[Yuyuko::kSecondTimer] == 99);
        SeedRandom(123);
        played_sound = 0;
        actor.StoryInput();
        assert(objects.size() == before + 12 && played_sound == 88);
        assert(actor.state[Yuyuko::kRingCount] == limits[i]);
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
        actor.state[Yuyuko::kRingTimer] = -29;
        actor.StoryInput();
        assert(!actor.state[Yuyuko::kRingCount] && actor.state[Yuyuko::kRingTimer] == 180);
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
    actor.story_countdown = 1;
    actor.StoryInput();
    assert(actor.objects->Active().empty());
    actor.hp = 75;
    actor.story_countdown = 0;
    actor.StoryInput();
    assert(actor.objects->Active().empty());
    actor.story_countdown = 1;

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
    actor.story_countdown = 0;
    actor.hp = 75;
    actor.max_hp = 100;
    actor.StoryInput();
    assert(actor.objects->Active().size() == 1 && actor.counters[2] == 180);
    assert(actor.objects->Active().front()->action == 941);
    g_Difficulty = saved;
}

void TestAliceStoryInput() {
    Setup left(kAlice), right(kPatchouli);
    Performer<Alice> actor(&left);
    Performer<Patchouli> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 711 && actor.counters[3] == 2 && actor.counters[2] == 725);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == 13);
    assert(actor.story_jump_speed.y == 10.5f && actor.story_jump_gravity == 0.5f);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[2] == 723);

    const int saved = g_Difficulty;
    const short limits[] = {8, 19, 26, 36};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        PreparePattern(actor, rival, 4, 1);
        actor.wave_doll_count = limits[level] - 1;
        actor.StoryInput();
        assert(actor.action == 720 && actor.counters[3] == 2);

        PreparePattern(actor, rival, 4, 1);
        actor.wave_doll_count = limits[level];
        SeedRandom(123);
        actor.StoryInput();
        assert(actor.action == Character::kStoryIdle && actor.counters[3] == 2);
        assert(actor.counters[2] == 143);
        actor.StoryInput();
        assert(actor.action == 701 && actor.counters[3] == 1);
    }
    g_Difficulty = saved;

    PreparePattern(actor, rival, 12, 0);
    actor.action_data[0] = actor.action_data[1] = 1;
    actor.StoryInput();
    assert(actor.action == 771 && !actor.action_data[0] && !actor.action_data[1]);
    PreparePattern(actor, rival, 16, 0);
    actor.StoryInput();
    assert(actor.action == 750 && actor.counters[2] == 0 && actor.counters[3] == 1);
}

void TestMeirinStoryInput() {
    Setup left(kMeirin), right(kReimu);
    Performer<Meirin> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    rival.position.x = 700.75f;
    SeedRandom(41);
    actor.StoryInput();
    assert(actor.counters[3] == 20 && actor.action == Character::kStoryIdle);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 708 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == -13 && actor.story_jump_speed.y == 6);

    // A roll of 25 selects the first attack unless it was just used.
    actor.action = Character::kStoryIdle;
    SeedRandom(41);
    actor.StoryInput();
    assert(actor.counters[3] == 10 && actor.counters[5] == 10);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 1);
    actor.action = Character::kStoryIdle;
    actor.counters[3] = 2;
    SeedRandom(41);
    actor.StoryInput();
    assert(actor.counters[3] == 11 && actor.counters[5] == 11);
    actor.StoryInput();
    assert(actor.action == 711 && actor.counters[3] == 1);

    PreparePattern(actor, rival, 0, 1);
    SeedRandom(2);
    actor.StoryInput();
    assert(actor.counters[3] == 21 && actor.story_walk_speed[0] == 20);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 707 && actor.story_jump_speed.x == 13);

    // The last far-range choice starts in this tick instead of the next.
    PreparePattern(actor, rival, 0, 1);
    rival.position.x = 1001;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 712 && actor.counters[3] == 1 && actor.counters[5] == 12);
    PreparePattern(actor, rival, 4, 1);
    actor.StoryInput();
    assert(actor.action == 720 && actor.counters[3] == 2 && actor.counters[2] == 60);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 721 && actor.counters[3] == 1 && actor.counters[2] == 60);
}

void TestIkuStoryInput() {
    Setup left(kIku), right(kSuwako);
    Performer<Iku> actor(&left);
    Performer<Suwako> rival(&right);
    const int saved = g_Difficulty;
    PreparePattern(actor, rival, 4, 1);
    g_Difficulty = 0;
    SeedRandom(2);
    actor.StoryInput();
    assert(actor.action == 701 && actor.counters[4] == 0 && actor.story_jump_speed.x == 1);
    PreparePattern(actor, rival, 4, 1);
    g_Difficulty = 3;
    rival.position.x = 401;
    SeedRandom(2);
    actor.StoryInput();
    assert(actor.action == 701 && actor.counters[4] == 1 && actor.story_jump_speed.x == 10);

    PreparePattern(actor, rival, 12, 0);
    actor.action = 730;
    actor.StoryInput();
    assert(actor.strike_immunity == 2 && actor.projectile_immunity == 2);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 740 && actor.counters[3] == 1);
    actor.sounds[0] = 96;
    actor.unknown_890[0] = 239;
    actor.unknown_890[1] = actor.unknown_890[2] = 0;
    SeedRandom(123);
    played_sound = 0;
    actor.StoryInput();
    std::list<CharacterObject*>& objects = actor.objects->Active();
    assert(objects.size() == 24 && played_sound == 96);
    int index = 0;
    for (std::list<CharacterObject*>::iterator it = objects.begin(); it != objects.end(); ++it) {
        CharacterObject* object = *it;
        assert(object->action == 930 && object->position.x == 400 && object->position.y == 100);
        assert(object->parameters[0] == index % 12 * 30 + (index < 12 ? 20 : 35));
        assert(object->parameters[1] == (index < 12 ? 4 : 6));
        assert(!object->parameters[2]);
        ++index;
    }

    g_Difficulty = 0;
    actor.unknown_890[0] = 59;
    SeedRandom(123);
    actor.StoryInput();
    assert(objects.size() == 26 && actor.unknown_890[1] == 2 && actor.unknown_890[2] == 1);
    std::list<CharacterObject*>::reverse_iterator it = objects.rbegin();
    CharacterObject* offset = *it++;
    assert((*it)->parameters[2] == 4);
    assert(!(*it)->parameters[0] && !(*it)->parameters[1]);
    assert(offset->parameters[0] == 250 && offset->parameters[1] == 362);
    assert(offset->parameters[2] == 2);
    assert(offset->position.x > 275 && offset->position.x < 277);
    assert(offset->position.y > -25 && offset->position.y < -23);
    for (int frame = 0; frame < 16; ++frame) {
        actor.StoryInput();
    }
    assert(objects.size() == 30 && !actor.unknown_890[1] && actor.unknown_890[2] == 17);
    // The middle difficulties both emit one ring on tick 300.
    // Hard increases the number of entries from ten to twelve.
    for (int level = 1; level <= 2; ++level) {
        g_Difficulty = level;
        const size_t before = objects.size();
        actor.unknown_890[0] = 299;
        actor.unknown_890[1] = actor.unknown_890[2] = 0;
        SeedRandom(123);
        actor.StoryInput();
        assert(objects.size() == before + (level == 1 ? 10 : 12));
        assert(actor.unknown_890[0] == 300);
    }
    g_Difficulty = saved;
}

void TestTenshiStoryInput() {
    Setup left(kTenshi), right(kReimu);
    Performer<Tenshi> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.counters[3] == 1);
    assert(actor.story_jump_speed.x == 8 && actor.story_jump_speed.y == 14);

    PreparePattern(actor, rival, 8, 1);
    const int saved = g_Difficulty;
    const int periods[] = {120, 80, 60, 50};
    std::list<CharacterObject*>& objects = actor.objects->Active();
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        actor.action = 731;
        actor.unknown_920[2] = periods[level] - 1;
        actor.StoryInput();
        assert(actor.unknown_920[2] == periods[level] && objects.size() == level);
        SeedRandom(123);
        actor.StoryInput();
        CharacterObject* drop = objects.back();
        assert(drop->action == 920 && drop->position.x == 832 && drop->position.y == 900);
        assert(drop->parameters[0] == 97 && drop->parameters[1] == 6 && drop->parameters[2] == 9);
    }

    PreparePattern(actor, rival, 16, 0);
    actor.StoryInput();
    assert(actor.action == 771);
    actor.action = 750;
    actor.sequence = 1;
    actor.action_data[3] = 1;
    actor.hp = 2500;
    actor.StoryInput();
    assert(actor.action_data[3] == 4 && actor.counters[3] == 1 && actor.counters[2] == 180);
    assert(actor.strike_immunity == 180 && actor.projectile_immunity == 180);
    assert(actor.action_values[4] == 2 && objects.size() == 7);
    CharacterObject* burst = objects.back();
    assert(burst->action == 940 && burst->position.x == 430 && burst->position.y == 120);
    assert(!burst->parameters[0] && !burst->parameters[1] && burst->parameters[2] == 18);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 4 && actor.counters[2] == 180);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 5 && actor.action_data[4] == 5);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 6 && !actor.action_data[4]);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 1 && actor.counters[2] == 120);
    actor.hp = 2499;
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 7 && actor.counters[2] == 60);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 8 && actor.action_data[4] == 6);
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 1 && actor.counters[2] == 30);
    g_Difficulty = saved;
}

void TestSuikaStoryInput() {
    Setup left(kSuika), right(kReimu);
    Performer<Suika> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.counters[3] == 3);
    assert(actor.story_jump_speed.x == -1 && actor.story_jump_speed.y == 10);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 711 && actor.counters[3] == 4);

    PreparePattern(actor, rival, 8, 2);
    actor.action = 730;
    actor.sequence = 1;
    SeedRandom(1);
    actor.StoryInput();
    assert(actor.counters[3] == 3 && actor.sequence == 2 && actor.counters[2] == 119);
    actor.counters[2] = 1;
    actor.speed.x = 8;
    actor.collision = AttackObject::kClashLost;
    SeedRandom(22);
    actor.StoryInput();
    assert(actor.speed.x == 0 && actor.counters[3] == 4 && actor.sequence == 3);
    assert(!actor.collision && actor.collision_limit == 1);

    actor.sequence = 1;
    rival.position.y = 200;
    SeedRandom(22);
    actor.StoryInput();
    assert(actor.counters[3] == 2 && actor.sequence == 9);
    actor.counters[3] = 5;
    actor.position.x = 1251;
    actor.StoryInput();
    assert(actor.counters[3] == 2 && actor.sequence == 7);

    PreparePattern(actor, rival, 16, 1);
    actor.StoryInput();
    assert(actor.counters[3] == 2 && actor.action == 750);
    actor.action = Character::kStoryIdle;
    actor.position.x = 960;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.counters[3] == 1 && actor.action == 701);
    assert(actor.story_jump_speed.x == -2 && actor.story_jump_speed.y == 14);
    actor.action = Character::kFirstHit;
    actor.channels.alpha = 60;
    actor.StoryInput();
    assert(!actor.counters[3] && actor.channels.alpha == 255);
}

void TestAyaStoryInput() {
    Setup left(kAya), right(kKomachi);
    Performer<Aya> actor(&left);
    Performer<Komachi> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 701 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == -13 && actor.story_jump_speed.y == 12);
    assert(actor.story_jump_gravity == 0.5f);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 1);

    PreparePattern(actor, rival, 4, 1);
    SeedRandom(79);
    actor.StoryInput();
    assert(actor.action == 721 && actor.counters[3] == 3);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 701 && actor.story_jump_speed.x == 6.25f);
    assert(actor.story_jump_speed.y == 16 && actor.counters[3] == 2);
    assert(RandomU32() == 2010334282U);
    PreparePattern(actor, rival, 8, 2);
    actor.position.x = 640;
    SeedRandom(7);
    actor.StoryInput();
    assert(actor.action == 703 && actor.story_jump_speed.x == -11);
    assert(actor.story_jump_speed.y == 11 && actor.counters[3] == 1);
    PreparePattern(actor, rival, 8, 2);
    actor.position.x = 641;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 702 && actor.direction == -1);
    assert(actor.story_jump_speed.x == 16 && actor.story_jump_speed.y == 9);
    PreparePattern(actor, rival, 16, 0);
    actor.StoryInput();
    assert(actor.skill_commands == 750);
    actor.action = 750;
    actor.StoryInput();
    assert(!actor.skill_commands);
}

void TestYukariWalk(Performer<Yukari>& actor, Performer<Reimu>& rival) {
    PreparePattern(actor, rival, 8, 1);
    actor.position.x = 179;
    actor.scatter_delay = 2;
    actor.scatter_timer = 0;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.action == 705 && actor.story_walk_speed[0] == 5);
    assert(actor.scatter_delay == 1 && actor.counters[2] == 50);
    actor.StoryInput();
    assert(actor.scatter_delay == 0 && actor.action == 730);
    actor.action = 705;
    actor.scatter_delay = 10;
    actor.counters[2] = 1;
    actor.StoryInput();
    assert(actor.counters[3] == 2 && actor.action == Character::kStoryIdle);
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.counters[3] == 1 && actor.action == 702 && actor.direction == 1);
    assert(actor.story_jump_speed.x == 8 && actor.story_jump_speed.y == 9);
    assert(actor.story_jump_gravity == 0.2f);

    for (int side = 0; side < 2; ++side) {
        PreparePattern(actor, rival, 8, 2);
        actor.position.x = 640.0f + side;
        actor.scatter_delay = 10;
        actor.scatter_timer = 0;
        SeedRandom(123);
        actor.StoryInput();
        assert(actor.action == 702 && actor.direction == (side ? -1 : 1));
        assert(actor.counters[3] == 1);
    }

    PreparePattern(actor, rival, 8, 1);
    actor.action = 730;
    actor.scatter_delay = 30;
    const int intervals[] = {10, 9, 8, 6};
    std::list<CharacterObject*>& objects = actor.objects->Active();
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        actor.scatter_timer = intervals[level] + 1;
        actor.StoryInput();
        assert(actor.scatter_timer == intervals[level] && objects.size() == level);
        SeedRandom(123);
        actor.StoryInput();
        CharacterObject* drop = objects.back();
        assert(drop->action == 920 && drop->layer == -1);
        assert(drop->position.x == 287 && drop->position.y == 22);
    }
    // The owner check clears the timer before the divisibility test.
    actor.hp = 0;
    actor.StoryInput();
    assert(actor.scatter_timer == -1 && objects.size() == 5);
}

void TestYukariTargets(Performer<Yukari>& actor, Performer<Reimu>& rival) {
    PreparePattern(actor, rival, 12, 1);
    actor.hp = 34;
    actor.max_hp = 100;
    actor.target_timer = actor.edge_timer = actor.counters[5] = 0;
    actor.StoryInput();
    assert(actor.action == 740 && actor.counters[3] == 2 && actor.counters[5] == 1);
    actor.action = Character::kStoryIdle;
    actor.counters[3] = 1;
    actor.StoryInput();
    assert(actor.action == 741 && actor.counters[5] == 2);
    actor.hp = 33;
    actor.action = Character::kStoryIdle;
    actor.counters[3] = 1;
    const int delays[] = {70, 70, 65, 60};
    std::list<CharacterObject*>& objects = actor.objects->Active();
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        actor.target_timer = 0;
        actor.StoryInput();
        assert(actor.target_timer == delays[level] - 1);
        assert(actor.action == 741 && actor.counters[5] == 3);
        CharacterObject* marker = objects.back();
        assert(marker->action == 930 && marker->position.x == 900 && marker->position.y == 100);
    }

    actor.sounds[22] = 55;
    actor.direction = -1;
    actor.edge_timer = 20;
    actor.edge_step = 0;
    actor.StoryInput();
    assert(actor.edge_step == 1 && actor.edge_timer == 19 && played_sound == 55);
    assert(objects.back()->position.x == 1280 && objects.back()->position.y == 100);
    actor.edge_timer = 10;
    actor.StoryInput();
    assert(actor.edge_step == 2 && objects.back()->position.y == 25);
    std::list<CharacterObject*>::reverse_iterator it = objects.rbegin();
    ++it;
    assert((*it)->position.x == 1280 && (*it)->position.y == 175);
    assert((*it)->parameters[1] == 40 && (*it)->parameters[2] == 1);
}

void TestYukariStoryInput() {
    Setup left(kYukari), right(kReimu);
    Performer<Yukari> actor(&left);
    Performer<Reimu> rival(&right);
    PreparePattern(actor, rival, 0, 1);
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 1);
    PreparePattern(actor, rival, 4, 1);
    actor.StoryInput();
    assert(actor.action == 720 && actor.counters[3] == 2);
    actor.action = Character::kStoryIdle;
    actor.StoryInput();
    assert(actor.action == 721 && actor.counters[3] == 1);

    const int saved = g_Difficulty;
    TestYukariWalk(actor, rival);
    TestYukariTargets(actor, rival);
    PreparePattern(actor, rival, 16, 0);
    actor.StoryInput();
    assert(actor.action == 771 && actor.counters[3] == 1);
    actor.sounds[53] = 56;
    actor.action = 750;
    actor.sequence = 2;
    const int counts[] = {6, 6, 8, 10};
    std::list<CharacterObject*>& objects = actor.objects->Active();
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        const size_t before = objects.size();
        actor.ring_tick = 299;
        actor.StoryInput();
        assert(actor.ring_tick == 300 && objects.size() == before);
        SeedRandom(123);
        actor.StoryInput();
        assert(actor.ring_tick == 301 && objects.size() == before + counts[level] + 1);
        CharacterObject* end = objects.back();
        assert(end->action == 940 && played_sound == 56);
        assert(end->parameters[0] == 610 - 360 / counts[level]);
        assert(end->parameters[1] == 360 / counts[level] && end->parameters[2] == 5);
    }
    g_Difficulty = saved;
}

void TestChirnoStoryInput() {
    Setup left(kChirno), right(kReimu);
    Performer<Chirno> actor(&left);
    Performer<Reimu> rival(&right);

    PreparePattern(actor, rival, 0, 0);
    actor.cards = 0;
    actor.StoryInput();
    assert(actor.action == Character::kStoryIdle);

    struct ChirnoFallbackProbe : public Performer<Chirno> {
        explicit ChirnoFallbackProbe(Setup* setup) : Performer<Chirno>(setup) {}
        virtual void CpuInput() { ++cpu_calls; }
    };
    ChirnoFallbackProbe fallback(&left);
    PreparePattern(fallback, rival, 248, 0);
    const int previous_cpu = cpu_calls;
    fallback.StoryInput();
    assert(cpu_calls == previous_cpu + 1 && fallback.action == Character::kIdle);

    // Cards 0..3: hit recovery randomizes steps 1..3; step 1 leaves y/gravity untouched.
    PreparePattern(actor, rival, 0, 0);
    actor.flag_868 = true;
    actor.action = Character::kFirstHit;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.flag_868 && actor.counters[3] == 3 && actor.counters[2] == 600);

    PreparePattern(actor, rival, 0, 0);
    actor.flag_868 = true;
    actor.StoryInput();
    assert(actor.action == Character::kStoryIdle && !actor.counters[3]);
    actor.flag_868 = false;
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[2] == 600 && actor.counters[3] == 1);

    PreparePattern(actor, rival, 0, 1);
    actor.direction = -1;
    actor.story_jump_speed.y = 3.5f;
    actor.story_jump_gravity = 0.75f;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 715 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == -16.0f);
    assert(actor.story_jump_speed.y == 3.5f && actor.story_jump_gravity == 0.75f);

    PreparePattern(actor, rival, 0, 2);
    rival.hp = 0;
    actor.StoryInput();
    assert(actor.counters[3] == 1 && actor.action == Character::kStoryIdle);
    rival.hp = 1;
    actor.counters[3] = 2;
    actor.StoryInput();
    assert(actor.action == 710 && actor.counters[3] == 3);

    PreparePattern(actor, rival, 0, 3);
    actor.position.x = 640;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 702 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == 10.0f && actor.story_jump_speed.y == 12.5f);
    assert(actor.story_jump_gravity == 0.4f);

    PreparePattern(actor, rival, 0, 3);
    actor.position.x = 641;
    SeedRandom(1);
    actor.StoryInput();
    assert(actor.direction == -1 && actor.action == 702 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == 8.0f && actor.story_jump_speed.y == 12.5f);
    assert(actor.story_jump_gravity == 0.4f);

    PreparePattern(actor, rival, 0, 4);
    actor.StoryInput();
    assert(actor.action == 711 && actor.counters[3] == 3);

    // Cards 4..7: hit recovery resets to step 1 with timer 180; 725 triggers 721 on expiry.
    PreparePattern(actor, rival, 4, 0);
    actor.flag_868 = true;
    actor.action = Character::kFirstHit;
    actor.StoryInput();
    assert(actor.flag_868 && actor.counters[3] == 1 && actor.counters[2] == 180);

    PreparePattern(actor, rival, 4, 0);
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[2] == 600 && actor.counters[3] == 1);

    PreparePattern(actor, rival, 4, 1);
    actor.action = 725;
    actor.counters[2] = 10;
    actor.StoryInput();
    assert(actor.action == 725 && actor.counters[3] == 2 && actor.counters[2] == 9);

    PreparePattern(actor, rival, 4, 1);
    actor.direction = -1;
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 725);
    assert(actor.counters[3] == 2 && actor.counters[2] == 60);

    PreparePattern(actor, rival, 4, 2);
    actor.action = 725;
    actor.counters[2] = 2;
    actor.StoryInput();
    assert(actor.action == 725 && actor.counters[2] == 1);
    actor.StoryInput();
    assert(actor.action == 721 && actor.counters[2] == 0);

    // Cards 8..11: omit flag_868 checks, jump back with 703, roll 730 vs 732.
    PreparePattern(actor, rival, 8, 0);
    actor.flag_868 = true;
    actor.StoryInput();
    assert(actor.action == 770 && actor.counters[3] == 1);

    PreparePattern(actor, rival, 8, 1);
    actor.direction = -1;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 703 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == -16.0f && actor.story_jump_speed.y == 12.0f);
    assert(actor.story_jump_gravity == 0.5f);

    PreparePattern(actor, rival, 8, 2);
    rival.hp = 0;
    actor.StoryInput();
    assert(actor.counters[3] == 1 && actor.action == Character::kStoryIdle);
    rival.hp = 1;
    actor.counters[3] = 2;
    actor.direction = -1;
    SeedRandom(1);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 730 && actor.counters[3] == 3);
    actor.counters[3] = 2;
    actor.action = Character::kStoryIdle;
    actor.direction = -1;
    SeedRandom(79);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 732 && actor.counters[3] == 3);

    PreparePattern(actor, rival, 8, 3);
    actor.position.x = 640;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 702 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == 8.0f && actor.story_jump_speed.y == 12.5f);
    assert(actor.story_jump_gravity == 0.4f);

    PreparePattern(actor, rival, 8, 3);
    actor.position.x = 641;
    SeedRandom(1);
    actor.StoryInput();
    assert(actor.direction == -1 && actor.action == 702 && actor.counters[3] == 2);
    assert(actor.story_jump_speed.x == 7.0f && actor.story_jump_speed.y == 12.5f);
    assert(actor.story_jump_gravity == 0.4f);

    PreparePattern(actor, rival, 8, 4);
    actor.direction = -1;
    SeedRandom(1);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 730 && actor.counters[3] == 3);
    actor.counters[3] = 4;
    actor.action = Character::kStoryIdle;
    actor.direction = -1;
    SeedRandom(123);
    actor.StoryInput();
    assert(actor.direction == 1 && actor.action == 732 && actor.counters[3] == 3);
}
