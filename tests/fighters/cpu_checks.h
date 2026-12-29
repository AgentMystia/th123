#pragma once

// Keep the opponent down for planning checks so only movement consumes
// random choices after the two per-frame rolls.
void PrepareCpu(CharacterEx& actor, Character& rival) {
    actor.opponent = &rival;
    actor.position.x = 400;
    actor.position.y = 0;
    actor.action = Character::kIdle;
    actor.direction = 1;
    actor.hp = rival.hp = 1000;
    actor.spirit = 1000;
    actor.cards = 0;
    actor.collision = AttackObject::kNoContact;
    actor.movement_commands = actor.skill_commands = 0;
    actor.input.horizontal = actor.input.vertical = 0;
    std::memset(actor.counters, 0, sizeof(actor.counters));
    rival.position.x = 500;
    rival.position.y = 0;
    rival.action = Character::kLastDown;
}

void TestCpuPlanning() {
    Setup left(kSakuya), right(kRemilia);
    Performer<Sakuya> actor(&left);
    Performer<Remilia> rival(&right);
    PrepareCpu(actor, rival);

    // Distances are truncated before the branch at 90. Selection takes
    // one frame, then the next frame holds the corresponding stick.
    rival.position.x = 490.75f;
    SeedRandom(86);
    actor.Sakuya::CpuInput();
    assert(actor.counters[5] == 202 && actor.counters[4] == 99);
    assert(actor.counters[3] == 20 && actor.counters[1] == 5);
    assert(!actor.input.horizontal && !actor.input.vertical);
    actor.Sakuya::CpuInput();
    assert(actor.input.horizontal == 1 && actor.input.vertical == -1);
    assert(actor.counters[1] == 5);
    actor.position.y = 1;
    SeedRandom(3);
    actor.Sakuya::CpuInput();
    assert(actor.counters[1] == 0 && actor.counters[2] == 42);
    assert(RandomU32() == 3607553667u);

    PrepareCpu(actor, rival);
    rival.position.x = 491;
    SeedRandom(86);
    actor.Sakuya::CpuInput();
    assert(actor.counters[3] == 20 && !actor.counters[1] && actor.counters[2] == 9);

    // The same roll jumps only when the airborne target is high enough.
    PrepareCpu(actor, rival);
    rival.position.x = 490;
    rival.position.y = 199;
    SeedRandom(180);
    actor.Sakuya::CpuInput();
    assert(actor.counters[3] == 9 && !actor.counters[1]);
    rival.position.y = 200;
    SeedRandom(180);
    actor.Sakuya::CpuInput();
    assert(actor.counters[1] == 7);
    actor.Sakuya::CpuInput();
    assert(actor.movement_commands == Character::kHighJump);

    PrepareCpu(actor, rival);
    actor.position.y = 120;
    rival.position.x = 900;
    SeedRandom(86);
    actor.Sakuya::CpuInput();
    assert(actor.counters[1] == 12 && actor.counters[2] == 47);
    actor.action = Character::kFlight;
    actor.Sakuya::CpuInput();
    assert(!actor.input.horizontal && actor.input.vertical == -1);
    assert(actor.input.buttons[3] == 1 && actor.counters[2] == 46);

    PrepareCpu(actor, rival);
    actor.position.y = 500;
    rival.position.y = 100;
    rival.position.x = 450;
    SeedRandom(91);
    actor.Sakuya::CpuInput();
    assert(actor.counters[3] == 32 && actor.counters[1] == 18 && actor.counters[2] == 14);
    actor.Sakuya::CpuInput();
    assert(actor.input.horizontal == -1 && actor.input.vertical == 1);
    assert(actor.input.buttons[3] == 1 && !actor.counters[1]);

    // Airborne opponents use a shorter waiting range from distance 520 on.
    PrepareCpu(actor, rival);
    actor.position.y = rival.position.y = 120;
    rival.position.x = 920;
    SeedRandom(58);
    actor.Sakuya::CpuInput();
    assert(actor.counters[3] == 45 && !actor.counters[1] && actor.counters[2] == 26);
}

void TestCpuCommands() {
    Setup left(kSakuya), right(kRemilia);
    Performer<Sakuya> actor(&left);
    Performer<Remilia> rival(&right);
    PrepareCpu(actor, rival);
    actor.counters[1] = 1;
    actor.counters[2] = 1;
    SeedRandom(3);
    actor.Sakuya::CpuInput();
    assert(actor.input.horizontal == 1 && !actor.counters[1] && actor.counters[2] == 42);
    actor.counters[1] = 2;
    actor.counters[2] = 1;
    SeedRandom(123);
    actor.Sakuya::CpuInput();
    assert(actor.input.horizontal == -1 && !actor.counters[1] && !actor.counters[2]);
    actor.counters[1] = 9;
    actor.counters[2] = 6;
    actor.direction = -1;
    actor.action = Character::kAirDashForward;
    actor.Sakuya::CpuInput();
    assert(actor.counters[1] == 9 && actor.counters[2] == 5);
    assert(actor.input.horizontal == -1 && actor.movement_commands == Character::kDoubleLeft);
    actor.action = Character::kIdle;
    actor.Sakuya::CpuInput();
    assert(!actor.counters[1] && actor.counters[2] == 4);

    actor.action = Character::kDashForward;
    actor.counters[1] = 100;
    actor.counters[2] = 3;
    actor.Sakuya::CpuInput();
    assert(actor.counters[1] == 100 && actor.input.buttons[0] == 2);
    rival.position.x = 620;
    actor.Sakuya::CpuInput();
    assert(!actor.input.buttons[0]);

    // A hit interrupts the old plan. The recovery check uses modulo while
    // the direction and the final roll use the division-based range helper.
    actor.action = Character::kFirstHit;
    actor.input.buttons[5] = 2;
    rival.hp = 0;
    SeedRandom(18);
    actor.Sakuya::CpuInput();
    assert(actor.input.buttons[0] == 1 && !actor.input.buttons[5]);
    assert(actor.input.horizontal == -1 && actor.counters[5] == 505);
    for (int i = 0; i < 5; ++i) {
        assert(actor.counters[i] == 0);
    }
}

void TestCpuAttack() {
    Setup left(kSakuya), right(kRemilia);
    Performer<Sakuya> actor(&left);
    Performer<Remilia> rival(&right);
    PrepareCpu(actor, rival);
    actor.action = 302;
    actor.collision = AttackObject::kHitContact;
    actor.counters[0] = 65;
    actor.counters[2] = 8;
    actor.Sakuya::CpuInput();
    assert(actor.input.buttons[1] == 2 && actor.input.vertical == 1 && !actor.skill_commands);
    actor.counters[0] = 66;
    actor.Sakuya::CpuInput();
    assert(actor.skill_commands == 2 && !actor.input.buttons[1]);
    actor.counters[0] = 80;
    actor.Sakuya::CpuInput();
    assert(!actor.skill_commands);
    actor.collision = AttackObject::kBlocked;
    actor.Sakuya::CpuInput();
    assert(actor.skill_commands == 32);

    PrepareCpu(actor, rival);
    actor.counters[2] = 5;
    rival.action = Character::kIdle;
    rival.position.x = 450;
    SeedRandom(2);
    actor.Sakuya::CpuInput();
    assert(actor.input.buttons[0] == 2 && actor.input.vertical == 0);
    actor.cards = 1;
    actor.hand.resize(1);
    actor.hand[0].id = 200;
    rival.position.x = 550;
    SeedRandom(54);
    actor.Sakuya::CpuInput();
    assert(actor.input.buttons[5] == 2 && !actor.input.buttons[0]);
}

void TestCpuWindSkills() {
    Setup left(kAya), right(kSakuya);
    Performer<Aya> actor(&left);
    Performer<Sakuya> rival(&right);
    PrepareCpu(actor, rival);
    rival.action = Character::kIdle;
    rival.position.x = 850;
    actor.counters[2] = 5;
    SeedRandom(9);
    actor.Aya::CpuInput();
    assert(actor.skill_commands == 1024);
    rival.position.y = 120;
    SeedRandom(54);
    actor.Aya::CpuInput();
    assert(actor.skill_commands == 512);
}

void TestCpuReimu() {
    Setup left(kReimu), right(kSakuya);
    Performer<Reimu> actor(&left);
    Performer<Sakuya> rival(&right);
    PrepareCpu(actor, rival);
    actor.counters[2] = 20;
    actor.action = 302;
    actor.collision = AttackObject::kHitContact;

    // A level-zero skill can interrupt the ordinary follow-up near
    // either wall. The threshold is strict and depends on facing.
    actor.skill_levels[7] = 0;
    actor.counters[0] = 66;
    actor.position.x = 880;
    actor.Reimu::CpuInput();
    assert(actor.skill_commands == 2);
    actor.position.x = 881;
    actor.Reimu::CpuInput();
    assert(actor.skill_commands == 512);
    actor.direction = -1;
    actor.Reimu::CpuInput();
    assert(actor.skill_commands == 2);
    actor.position.x = 299;
    actor.Reimu::CpuInput();
    assert(actor.skill_commands == 512);
    actor.skill_levels[7] = 1;
    actor.Reimu::CpuInput();
    assert(actor.skill_commands == 2);

    actor.counters[0] = 82;
    actor.collision = AttackObject::kBlocked;
    actor.skill_levels[5] = 0;
    actor.Reimu::CpuInput();
    assert(!actor.skill_commands);
    actor.skill_levels[5] = 1;
    actor.Reimu::CpuInput();
    assert(actor.skill_commands == 64);

    actor.counters[0] = 98;
    actor.cards = 1;
    actor.hand.resize(1);
    actor.hand[0].id = 206;
    actor.Reimu::CpuInput();
    assert(actor.input.buttons[5] == 2);
    actor.hand[0].id = 214;
    actor.collision = AttackObject::kHitContact;
    actor.position.x = 200;
    actor.Reimu::CpuInput();
    assert(!actor.input.buttons[5]);
    actor.position.x = 199;
    actor.Reimu::CpuInput();
    assert(actor.input.buttons[5] == 2);
}

void TestCpuMarisa() {
    Setup left(kMarisa), right(kRemilia);
    Performer<Marisa> actor(&left);
    Performer<Remilia> rival(&right);
    PrepareCpu(actor, rival);
    actor.counters[2] = 15;
    actor.action = 302;
    actor.collision = AttackObject::kBlocked;
    actor.skill_levels[5] = 0;
    actor.counters[0] = 25;
    actor.Marisa::CpuInput();
    assert(actor.skill_commands == 512);
    rival.position.x = 600;
    actor.Marisa::CpuInput();
    assert(actor.skill_commands == 2);
    actor.counters[0] = 75;
    actor.Marisa::CpuInput();
    assert(actor.skill_commands == 32);
    actor.counters[0] = 76;
    actor.Marisa::CpuInput();
    assert(actor.skill_commands == 0x20000000);

    // These extra dash commands hold the same direction but use different
    // buttons. The A dash would already be out of range here.
    actor.action = Character::kDashForward;
    actor.counters[0] = 1;
    rival.position.x = 719;
    actor.counters[1] = 101;
    actor.Marisa::CpuInput();
    assert(actor.input.buttons[1] == 2 && !actor.input.buttons[2]);
    actor.counters[1] = 102;
    actor.Marisa::CpuInput();
    assert(!actor.input.buttons[1] && actor.input.buttons[2] == 2);
    rival.position.x = 720;
    actor.Marisa::CpuInput();
    assert(!actor.input.buttons[1] && !actor.input.buttons[2]);
}

void TestCpuAlice() {
    Setup left(kAlice), right(kSakuya);
    Performer<Alice> actor(&left);
    Performer<Sakuya> rival(&right);
    PrepareCpu(actor, rival);
    actor.counters[2] = 20;
    actor.action = 301;
    actor.collision = AttackObject::kHitContact;

    // Alice's opening roll has twice the range of the normal cancel roll.
    SeedRandom(123);
    actor.Alice::CpuInput();
    assert(actor.counters[0] == 142);

    // In 302, card 200 is only a choice on block. In 305 card 202
    // instead needs a clean hit.
    actor.cards = 1;
    actor.hand.resize(1);
    actor.counters[0] = 98;
    actor.hand[0].id = 200;
    actor.action = 302;
    actor.Alice::CpuInput();
    assert(!actor.input.buttons[5]);
    actor.collision = AttackObject::kBlocked;
    actor.Alice::CpuInput();
    assert(actor.input.buttons[5] == 2);
    actor.hand[0].id = 202;
    actor.action = 305;
    actor.Alice::CpuInput();
    assert(!actor.input.buttons[5]);
    actor.collision = AttackObject::kHitContact;
    actor.Alice::CpuInput();
    assert(actor.input.buttons[5] == 2);

    // Card 204 stops just short of 540. Card 206 needs more than 320.
    // The same follow-up choices start at 95 in action 402 and at 98 in 410.
    actor.action = 402;
    actor.hand[0].id = 204;
    actor.counters[0] = 95;
    rival.position.x = 940;
    actor.Alice::CpuInput();
    assert(!actor.input.buttons[5]);
    rival.position.x = 939;
    actor.Alice::CpuInput();
    assert(actor.input.buttons[5] == 2);
    actor.action = 410;
    actor.hand[0].id = 206;
    rival.position.x = 721;
    actor.counters[0] = 97;
    actor.Alice::CpuInput();
    assert(!actor.input.buttons[5]);
    actor.counters[0] = 98;
    actor.Alice::CpuInput();
    assert(actor.input.buttons[5] == 2);
    rival.position.x = 720;
    actor.Alice::CpuInput();
    assert(!actor.input.buttons[5]);

    // A delayed follow-up waits until its selected hit lands.
    actor.action = 400;
    actor.counters[0] = 6;
    actor.counters[3] = 2;
    actor.counters[4] = 0;
    actor.Alice::CpuInput();
    assert(actor.counters[4] == 1 && !actor.input.buttons[2]);
    actor.Alice::CpuInput();
    assert(actor.counters[4] == 2 && actor.input.buttons[2] == 2);
    assert(actor.input.horizontal == 0 && actor.input.vertical == 1);

    // At this spacing under an airborne opponent, roll 71 is a dash
    // forward with a 20-frame minimum.
    PrepareCpu(actor, rival);
    actor.action = 301;
    actor.counters[4] = 1;
    rival.position.x = 940;
    rival.position.y = 100;
    SeedRandom(123);
    actor.Alice::CpuInput();
    assert(actor.counters[3] == 71 && actor.counters[1] == 9);
    assert(actor.counters[2] == 28);
}
