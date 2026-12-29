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
