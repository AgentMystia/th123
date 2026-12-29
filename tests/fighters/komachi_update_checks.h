#pragma once

namespace {

void TestKomachiCoins() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.hit_stop = 1;
    fighter.spirit_trigger_time = 2;
    fighter.Update();
    assert(fighter.spirit_trigger_time == 1 && fighter.center_x == 0 && fighter.center_y == 106);
    assert(!fighter.frame_time);
    fighter.hit_stop = 0;
    fighter.position.x = 600;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.spirit = 1000;
    fighter.recharge_delay = 0;
    fighter.SetAction(401);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.spirit_trigger_time == 0 && fighter.spirit == 800 &&
           fighter.recharge_delay == 45);
    assert(fighter.action_data[0] == 1 && fighter.action_values[2] == -20);
    assert(fighter.objects->Active().empty());
    for (int tick = 0; tick < 14; ++tick) {
        fighter.Update();
        assert(fighter.action_data[1] == tick + 1);
    }
    assert(fighter.objects->Active().size() == 6);
    const CharacterObject& first = *fighter.objects->Active().front();
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(first.action == 800 && first.position.x == 713 && first.position.y == 128);
    assert(first.parameters[0] == -5 && first.parameters[1] == 10 && first.parameters[2] == 0);
    assert(last.parameters[0] == -30 && last.parameters[1] == 15 && last.parameters[2] == 2);

    fighter.input.buttons[1] = 1;
    fighter.SetAction(400);
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.action_data[0] == 0);
    effects.Check(fighter, 62, 565, 155, 1);
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    for (int i = 0; i < 24; ++i) {
        fighter.Update();
    }
    assert(fighter.objects->Active().size() == 16 && fighter.action_data[2] == 10);
    assert(fighter.spirit == 600);
}

void TestKomachiAirLandings() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    static const short actions[] = {404, 405, 406, 414, 415, 416, 507, 508, 562, 567};
    for (int i = 0; i < 10; ++i) {
        const short action = actions[i];
        fighter.position.y = fighter.GroundHeight();
        fighter.SetAction(action);
        fighter.speed.x = 4;
        fighter.speed.y = -3;
        fighter.gravity.y = 0.25f;
        fighter.air_moves = 2;
        fighter.Update();
        assert(fighter.sequence == (action < 562 ? 2 : 5));
        assert(!fighter.speed.x && !fighter.speed.y && !fighter.gravity.y);
        assert(fighter.air_moves == (action == 507 || action == 508 ? 2 : 0));
    }
    fighter.SetAction(405);
    fighter.position.y = 60;
    BeforeNextFrame(fighter, 12);
    fighter.Update();
    assert(fighter.sequence == 0 && fighter.gravity.y == 0.5f);
    fighter.SetAction(416);
    fighter.SetSequence(1);
    BeforeNextFrame(fighter, 9);
    fighter.Update();
    assert(fighter.speed.x == -5 && fighter.speed.y == 7.5f && fighter.gravity.y == 0.5f);
    assert(fighter.objects->Active().size() == 4);
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(last.action == 801 && last.parameters[0] == 35 && last.parameters[1] == 16);
}

// Both cards start with the same flash. The ring belongs to frame 7 on
// 601 and frame 6 on 604, and only 601 moves forward during the windup.
void TestKomachiSpellOpening() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.auxiliary_textures.assign(5, 0);
    fighter.position.x = 600;
    fighter.position.y = 0;
    const int weather = g_WeatherId;
    g_WeatherId = 0;
    for (int pass = 0; pass < 2; ++pass) {
        const short action = pass ? 604 : 601;
        fighter.SetAction(action);
        fighter.direction = pass ? -1 : 1;
        fighter.pending_time_stop = 0;
        BeforeNextFrame(fighter, 2);
        fighter.Update();
        assert(fighter.pending_time_stop == 40);
        effects.Check(fighter, 115, 600 + fighter.direction * 71, 73, 1);
        BeforeNextFrame(fighter, 4);
        fighter.Update();
        assert(fighter.speed.x == (pass ? 0 : 20));

        SeedRandom(421 + pass);
        float angles[8];
        for (int i = 0; i < 8; ++i) {
            angles[i] = i * 45 + 30.0f + RandomRange(40);
        }
        const unsigned int following = RandomU32();
        SeedRandom(421 + pass);
        const size_t start = fighter.objects->Active().size();
        BeforeNextFrame(fighter, pass ? 6 : 7);
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 8 && RandomU32() == following);
        std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
        for (int i = 7; i >= 0; --i) {
            const CharacterObject& coin = **it++;
            assert(coin.action == 817 && coin.parameters[0] == angles[i]);
            assert(coin.parameters[1] == 13 && coin.parameters[2] == 2);
            assert(coin.position.x == 600 + fighter.direction * 120 && coin.position.y == 0);
            assert(coin.direction == fighter.direction);
            assert(coin.layer == (angles[i] <= 180 ? 1 : -1));
        }
        BeforeNextFrame(fighter, 8);
        fighter.Update();
        assert(!fighter.speed.x);
    }
    g_WeatherId = weather;
    g_BackgroundManager = 0;
}

void TestKomachiLifeCards() {
    BackgroundManager background;
    TestBattle battle;
    g_BackgroundManager = &background;
    g_BattleManager = &battle;
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Komachi target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.auxiliary_textures.assign(5, 0);
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 500;
    target.position.x = 700;
    for (int pass = 0; pass < 2; ++pass) {
        fighter.SetAction(601);
        target.hp = pass ? 2 : 301;
        fighter.collision = AttackObject::kHitContact;
        fighter.Update();
        assert(fighter.sequence == 1 && target.action == 102);
        assert(fighter.objects->Active().back()->action == 851);
        BeforeNextFrame(fighter, 14);
        impact.attacker = &fighter;
        impact.target = &target;
        impact.hits = 0;
        fighter.Update();
        assert(impact.hits == 1 && impact.base_damage == (pass ? 0 : 150));
        assert(impact.rate == 850 && !impact.scale);
        assert(target.action == 74 && target.limit == 100);
        assert(target.speed.x == -35 && target.speed.y == 15);
        effects.Check(fighter, 12, target.position.x, target.position.y + 100, 1);
    }

    fighter.SetAction(604);
    fighter.hp = 6400;
    target.hp = 2900;
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(fighter.sequence == 1 && target.action == 102);
    const size_t start = fighter.objects->Active().size();
    BeforeNextSequence(fighter, 2);
    fighter.Update();
    assert(fighter.objects->Active().size() == start + 16);
    fighter.action_data[0] = 1;
    fighter.Update();
    assert(fighter.hp == 2900 && target.hp == 6400);
    assert(fighter.objects->Active().size() == start + 38);
    assert(fighter.action_data[0] == 2 && fighter.action_data[1] == 1);
    for (int i = 1; i < 29; ++i) {
        fighter.Update();
    }
    assert(fighter.sequence == 2 && target.action == 102);
    fighter.Update();
    assert(fighter.sequence == 3 && target.action == 71);
    assert(fighter.hp == 2900 && target.hp == 6400);
    g_BackgroundManager = 0;
    g_BattleManager = 0;
}

void TestKomachiStory() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Komachi target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 500;
    target.position.x = 700;
    fighter.position.y = 0;
    target.position.y = 0;

    static const int periods[] = {20, 15, 10, 10};
    static const int counts[] = {6, 8, 12, 16};
    const int saved = g_Difficulty;
    for (int difficulty = 0; difficulty <= 3; ++difficulty) {
        g_Difficulty = difficulty;
        fighter.SetAction(710);
        fighter.action_values[1] = -200;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_data[3] == periods[difficulty]);
        const size_t start = fighter.objects->Active().size();
        for (int tick = 0; tick < periods[difficulty]; ++tick) {
            fighter.Update();
        }
        assert(fighter.objects->Active().size() == start + 1);
        const CharacterObject& spirit = *fighter.objects->Active().back();
        assert(spirit.action == 900 && spirit.parameters[1] == 0);
        assert(spirit.position.x == fighter.action_values[0]);
        assert(spirit.position.y == fighter.action_values[1]);
        assert(fighter.action_values[2] >= 50 && fighter.action_values[2] < 200);
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 2);
        assert(fighter.objects->Active().back()->parameters[1] == 2);

        fighter.SetAction(720);
        fighter.SetSequence(2);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        const CharacterObject& seal = *fighter.objects->Active().back();
        assert(seal.action == 901 && seal.position.x == 700 && seal.position.y == 1000);
        assert(seal.parameters[1] == -50 - 10 * difficulty &&
               seal.parameters[2] == 10 + difficulty);

        fighter.SetAction(730);
        BeforeNextSequence(fighter, 1);
        const size_t before = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.objects->Active().size() == before + counts[difficulty]);
        const CharacterObject& ring = *fighter.objects->Active().back();
        assert(ring.action == 902 && ring.parameters[1] == (difficulty == 3 ? 4 : 5));
        assert(ring.parameters[2] == 0);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    for (int level = -1; level <= 4; level += 5) {
        g_Difficulty = level;
        fighter.SetAction(710);
        fighter.action_data[3] = 10;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(!fighter.action_data[3]);
        const size_t start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.sequence_time == 1);
        fighter.sequence_time = 120;
        fighter.Update();
        assert(fighter.sequence == 2 && fighter.objects->Active().size() == start);
    }
#endif
    g_Difficulty = saved;

    for (int pass = 0; pass < 2; ++pass) {
        fighter.SetAction(732);
        target.SetAction(pass ? 501 : 601);
        BeforeNextSequence(fighter, 2);
        fighter.Update();
        assert(fighter.position.x == (pass ? 700 : 500));
        assert(target.position.x == (pass ? 500 : 700));
        assert(fighter.action_data[4] == 1);
    }
}

void TestKomachiSkills() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Komachi target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 500;
    fighter.position.y = 0;
    target.position.x = 700;
    target.position.y = 0;

    for (int heavy = 0; heavy < 2; ++heavy) {
        for (int button = 0; button < 2; ++button) {
            fighter.SetAction(530 + heavy);
            fighter.SetSequence(1);
            fighter.skill_levels[9] = 2;
            fighter.speed.x = 14;
            fighter.gravity.x = 2;
            fighter.input.buttons[button] = 1;
            fighter.Update();
            assert(fighter.sequence == (heavy == button ? 5 : 7));
            assert(fighter.collision == AttackObject::kNoContact && fighter.collision_limit == 1);
            assert(fighter.speed.x == 15);
            fighter.input.buttons[button] = 0;
        }
    }
    fighter.SetAction(530);
    fighter.SetSequence(1);
    fighter.speed.x = 15;
    fighter.gravity.x = 0;
    fighter.skill_levels[9] = 1;
    fighter.input.buttons[1] = 1;
    fighter.Update();
    assert(fighter.sequence == 1);
    fighter.collision = AttackObject::kBlocked;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.collision == AttackObject::kNoContact);

    for (int level = 1; level <= 3; ++level) {
        fighter.SetAction(550);
        fighter.SetSequence(1);
        fighter.sequence_time = 4;
        fighter.skill_levels[10] = level;
        fighter.input.buttons[2] = 1;
        fighter.Update();
        assert(fighter.sequence == level + 2 && fighter.collision == AttackObject::kNoContact);
    }
    fighter.SetAction(551);
    fighter.SetSequence(1);
    fighter.input.buttons[2] = 0;
    fighter.sequence_time = 4;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.charging);
}

void TestKomachiAirFans() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Komachi target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 500;
    fighter.position.y = 200;
    fighter.direction = 1;
    target.position.x = 700;
    target.position.y = 200;
    // The retail branches test slot 4 but produce the same object for
    // both values. Compare the parameters and the number of random draws.
    SeedRandom(122);
    const int scatter = RandomU32() % 60;
    const int pose = RandomRange(4);
    const unsigned int next = RandomU32();
    for (int flag = 0; flag <= 1; ++flag) {
        fighter.SetAction(562);
        fighter.SetSequence(2);
        fighter.action_data[0] = 1;
        fighter.action_data[4] = flag;
        SeedRandom(122);
        fighter.Update();
        assert(fighter.action_data[0] == 2 && RandomU32() == next);
        const CharacterObject& shot = *fighter.objects->Active().back();
        assert(shot.action == 808 && shot.position.x == 544 && shot.position.y == 285);
        assert(shot.parameters[0] == fighter.action_data[2] + 30 - scatter);
        assert(shot.parameters[1] == 15 && shot.parameters[2] == pose);

        fighter.SetAction(567);
        fighter.SetSequence(2);
        fighter.SetFrame(2);
        fighter.action_data[4] = flag;
        fighter.Update();
        const CharacterObject& wide = *fighter.objects->Active().back();
        assert(wide.action == 824 && wide.position.x == 548 && wide.position.y == 304);
        assert(!wide.parameters[0] && !wide.parameters[1] && !wide.parameters[2]);
    }
}

void TestKomachiBreak() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Komachi target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 700;
    fighter.position.y = 0;
    target.position.x = 500;
    fighter.hit_stop = 1;
    fighter.control_mode = Character::kStoryOpponent;
    fighter.hand.resize(1);
    fighter.cards = 1;
    for (int id = 0; id <= 9; ++id) {
        fighter.SetAction(Character::kStoryIdle);
        fighter.hand[0].id = id;
        fighter.direction = 1;
        fighter.unknown_7f6 = 1;
        fighter.unknown_6f4 = 10;
        fighter.unknown_6e8 = 500;
        fighter.unknown_6e4 = 2;
        fighter.accumulated_damage = 499;
        fighter.Update();
        assert(fighter.unknown_6e4 == (id == 9 ? 2 : 1));
        assert(fighter.action == Character::kStoryIdle);
        fighter.accumulated_damage = 500;
        fighter.Update();
        if (id == 9) {
            assert(fighter.action == Character::kStoryIdle && fighter.direction == 1);
            continue;
        }
        assert(fighter.action == 149 && fighter.direction == -1);
        assert(!fighter.unknown_7f6 && !fighter.unknown_6f4);
        assert(fighter.speed.x == -3 && fighter.speed.y == 17.5f);
        effects.Check(fighter, 68, 700, 100, 1);
    }
}

void TestKomachiForwardDash() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 400;
    fighter.position.y = 0;
    fighter.direction = 1;
    for (int escape = 0; escape < 2; ++escape) {
        const short action = escape ? Character::kEscapeForward : Character::kDashForward;
        fighter.SetAction(action);
        fighter.input.horizontal = 0;
        fighter.input.vertical = 0;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action == action && fighter.speed.x == (escape ? 5 : 10));
        effects.Check(fighter, 126, 400, 80, 1);
        const int minimum = escape ? 15 : 9;
        for (int tick = 1; tick < minimum; ++tick) {
            fighter.Update();
        }
        assert(fighter.action == action && fighter.action_data[0] == minimum);
        fighter.Update();
        assert(fighter.action == Character::kDashStop);
    }

    for (int horizontal = 0; horizontal <= 1; ++horizontal) {
        fighter.SetAction(Character::kDashForward);
        fighter.input.horizontal = horizontal;
        fighter.input.vertical = -1;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action == 211 + horizontal);
    }
    fighter.SetAction(Character::kEscapeForward);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action == Character::kEscapeForward);
    fighter.action_data[0] = 45;
    fighter.Update();
    assert(fighter.action == Character::kDashStop);
}

void TestKomachiUpdate() {
    TestKomachiCoins();
    TestKomachiAirLandings();
    TestKomachiSpellOpening();
    TestKomachiLifeCards();
    TestKomachiStory();
    TestKomachiSkills();
    TestKomachiAirFans();
    TestKomachiBreak();
    TestKomachiForwardDash();
}

} // namespace
