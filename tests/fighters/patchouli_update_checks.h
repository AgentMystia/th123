#pragma once

namespace {

void PreparePatchouli(Patchouli& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(16, 0);
    fighter.objects->ClearObjects();
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.hp = 8000;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.skill_scale = 1;
    fighter.recharge_delay = 0;
}

void TestPatchouliTimers() {
    Setup left(kPatchouli), right(kPatchouli);
    Patchouli fighter(&left), opponent(&right);
    PreparePatchouli(fighter);
    PreparePatchouli(opponent);
    fighter.opponent = &opponent;
    fighter.hit_stop = 1;
    fighter.spell_605_time = 20;
    fighter.spell_606_time = 30;
    fighter.push_strength = 1;
    fighter.skill_levels[2] = 3;
    opponent.position.x = 700;
    opponent.direction = 1;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 103 && fighter.frame_time == 0);
    assert(fighter.spell_605_time == 19 && fighter.spell_606_time == 29);
    assert(fighter.card_gain_scale == 0 && fighter.recoil_x == 0.75f);

    fighter.SetAction(600);
    opponent.direction = -1;
    fighter.Update();
    assert(fighter.spell_605_time == 0 && fighter.spell_606_time == 28);
    assert(fighter.recoil_x == -0.5f);
    opponent.hp = 0;
    fighter.Update();
    assert(fighter.spell_606_time == 0);
    fighter.Update();
    assert(fighter.push_strength == 0 && fighter.recoil_x == 0);
}

void TestPatchouliGuard() {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    fighter.time_stop = 1;
    fighter.direction = -1;
    const int actions[] = {150, 154, 158};
    const int height[] = {94, 60, 100};
    for (int i = 0; i < 3; ++i) {
        fighter.SetAction(actions[i]);
        fighter.guard_effect_active = 0;
        fighter.Update();
        fighter.Update();
        assert(fighter.objects->Active().size() == static_cast<unsigned>(i + 1));
        const CharacterObject& guard = *fighter.objects->Active().back();
        assert(guard.action == 998 && guard.position.x == 583);
        assert(guard.position.y == height[i] && !fighter.frame_time);
    }
}

void TestPatchouliApex() {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    fighter.SetAction(Character::kJumpForward);
    fighter.horizontal_scale = 1;
    fighter.speed_bonus = 0;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == 3 && fighter.speed.y == 13 && fighter.gravity.y == 0.4f);
    fighter.position.y = 200;
    fighter.speed.y = 4.5f;
    fighter.gravity.y = 0.5f;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.speed.y == 4);
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.y == 3.5f);
}

void TestPatchouliFlight() {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    fighter.SetAction(Character::kFlight);
    fighter.input.buttons[3] = 1;
    fighter.position.y = 700;
    fighter.action_values[0] = 8;
    fighter.action_values[1] = 182;
    fighter.action_data[1] = 180;
    fighter.weather = Character::kFreeGuardEscape;
    fighter.SetSequence(4);
    fighter.Update();
    // The turn is chosen before the heading wraps through -180.
    assert(fighter.action_data[2] == -2 && fighter.action_values[1] == -183);
    assert(fighter.sequence == 6 && fighter.spirit == 996);
    assert(fighter.speed.x < 0 && fighter.speed.y == 0);

    fighter.action_values[1] = 85;
    fighter.action_data[1] = 90;
    fighter.weather = -1;
    fighter.Update();
    assert(fighter.action_values[1] == 89 && fighter.spirit == 988);
    assert(fighter.sequence == 8 && fighter.speed.y == 0);
    fighter.SetFrame(3);
    fighter.action_data[3] = 12;
    fighter.input.buttons[3] = 0;
    fighter.Update();
    assert(fighter.sequence == 11 && fighter.frame == 3);
}

void TestPatchouliShield(int action, int level) {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    EffectTrace effects;
    fighter.position.y = action >= 547 ? 200 : 0;
    fighter.SetAction(action);
    fighter.skill_levels[7] = static_cast<char>(level);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);
    // The aerial actions start with a separate wind effect behind the fighter.
    assert(fighter.objects->Active().size() == (action >= 547 ? 2u : 1u));
    if (action >= 547) {
        const CharacterObject& wind = *fighter.objects->Active().front();
        assert(wind.action == 821 && wind.parameters[2] == 10 && wind.layer == -1);
    }
    const CharacterObject& shield = *fighter.objects->Active().back();
    assert(shield.action == 821 && shield.parameters[2] == 0 && shield.layer == 1);
    assert(shield.position.x == 740);
    assert(shield.position.y == fighter.position.y + 110);
    assert(fighter.collision == AttackObject::kHitContact);

    fighter.SetSequence(3);
    fighter.SetFrame(0);
    fighter.frame_time = level >= 4 ? 1 : 2;
    fighter.gravity.y = 0;
    fighter.Update();
    if (level >= 2) {
        assert(fighter.frame == 1 && fighter.frame_time == 0);
        assert(fighter.gravity.y == (action >= 547 ? 0.5f : 0));
    } else {
        assert(fighter.frame == 0 && fighter.frame_time == 3);
    }

    fighter.SetFrame(4);
    fighter.frame_time = 1;
    fighter.Update();
    if (level >= 4) {
        assert(fighter.action == (action >= 547 ? Character::kFalling : Character::kIdle));
        return;
    }
    assert(fighter.action == action && fighter.skill_index == 7 && fighter.frame_time == 2);
    fighter.Update();
    if (level >= 2) {
        assert(fighter.action == (action >= 547 ? Character::kFalling : Character::kIdle));
    } else {
        assert(fighter.action == action && fighter.frame_time == 3);
    }
}

void TestPatchouliStoneRing(int action, int level) {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    fighter.SetAction(action);
    fighter.skill_levels[4] = static_cast<char>(level);
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);
    assert(fighter.action_data[0] == 1 && fighter.objects->Active().empty());

    const int counts[] = {5, 6, 6, 7, 8, 5};
    for (int i = 0; i <= counts[level]; ++i) {
        fighter.Update();
    }
    assert(fighter.objects->Active().size() == static_cast<unsigned>(counts[level]));
    const CharacterObject& first = *fighter.objects->Active().front();
    assert(first.action == 830 && first.position.x == (action == 580 ? 940 : 1190));
    assert(first.parameters[3] == 0);
    assert(fighter.objects->Active().back()->parameters[3] == 4 * (counts[level] - 1));
}

void TestPatchouliColumn(int action, int level) {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    EffectTrace effects;
    fighter.SetAction(action);
    fighter.skill_levels[9] = static_cast<char>(level);
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.skill_index == 9 && fighter.spirit == 800 && fighter.card_gauge == 50);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& column = *fighter.objects->Active().front();
    assert(column.action == 831 && column.direction == 1);
    assert(column.position.x == (level == 4 ? 530 : 540));
    assert(column.position.y == (level == 4 ? -380 : -320));
    assert(column.parameters[0] == -95 && column.parameters[1] == 100);
    assert(column.parameters[2] == (level == 4 ? 3 : 0));
#ifndef TH123_MATCH_RETAIL_LAYOUT
    assert(column.parameters[3] == 0);
#endif
}

void TestPatchouliElements() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    EffectTrace effects;
    fighter.SetAction(605);
    fighter.SetSequence(1);
    fighter.action_values[0] = 9;
    fighter.Update();
    assert(fighter.action_values[0] == 10 && fighter.objects->Active().size() == 13);
    fighter.objects->ClearObjects();
    fighter.sequence_time = 10;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.spell_605_time == 1200);
    assert(fighter.objects->Active().size() == 40);
    int i = 0;
    for (std::list<CharacterObject*>::iterator it = fighter.objects->Active().begin();
         it != fighter.objects->Active().end(); ++it, ++i) {
        const CharacterObject& shot = **it;
        assert(shot.action == 855 && shot.position.x == 640 && shot.position.y == 100);
        if (i < 10) {
            assert(shot.parameters[0] == 72 * (i % 5));
            assert(shot.parameters[1] == (i < 5 ? 0 : 25));
            assert(shot.parameters[2] == (i < 5 ? i : i + 15));
        } else {
            assert(shot.parameters[0] >= 0 && shot.parameters[0] < 360);
            assert(shot.parameters[1] >= 15 && shot.parameters[1] < 30);
            assert(shot.parameters[2] == i % 5 + 5);
        }
    }
    g_BackgroundManager = 0;
}

void TestPatchouliRing() {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    EffectTrace effects;
    fighter.SetAction(302);
    fighter.SetSequence(1);
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.objects->Active().size() == 8);
    int angle = 0;
    for (std::list<CharacterObject*>::iterator it = fighter.objects->Active().begin();
         it != fighter.objects->Active().end(); ++it, angle += 45) {
        const CharacterObject& shot = **it;
        assert(shot.action == 820 && shot.parameters[1] == 12 && shot.parameters[2] == 0);
        assert(shot.parameters[0] >= angle && shot.parameters[0] < angle + 30);
        assert(shot.layer == (angle < 180 ? 1 : -1));
    }
}

void TestPatchouliGroundColumn(int action, float opponent_x, float expected_x) {
    Setup left(kPatchouli), right(kPatchouli);
    Patchouli fighter(&left), opponent(&right);
    PreparePatchouli(fighter);
    PreparePatchouli(opponent);
    fighter.opponent = &opponent;
    opponent.position.x = opponent_x;
    fighter.SetAction(action);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.skill_index == 1 && fighter.spirit == 800 && fighter.card_gauge == 50);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& column = *fighter.objects->Active().front();
    assert(column.action == 815 && column.position.x == expected_x && !column.position.y);
    assert(column.parameters[0] == 0 && column.parameters[1] == 30 && column.parameters[2] == 4);
}

void TestPatchouliArmor(int action, int level, int duration) {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    EffectTrace effects;
    fighter.SetAction(action);
    fighter.skill_levels[14] = static_cast<char>(level);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.objects->Active().size() == 17 && fighter.armor_time == duration);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);
    fighter.hit_stop = 1;
    fighter.stagger_scale = fighter.defense_scale = 1;
    fighter.Update();
    assert(fighter.armor_time == duration - 1 && fighter.stagger_scale == 0);
    const float expected = level == 1 ? 0.8f : 0.5f;
    assert(fighter.defense_scale > expected - 0.0001f &&
           fighter.defense_scale < expected + 0.0001f);
    fighter.accumulated_damage = 1;
    fighter.Update();
    assert(!fighter.armor_time);
}

void TestPatchouliOrbit(int difficulty) {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    g_Difficulty = difficulty;
    fighter.SetAction(710);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);
    const CharacterObject& core = *fighter.objects->Active().back();
    assert(core.action == 900 && core.parameters[2] == 3);
    assert(core.parameters[3] == 8 + difficulty * 4);
    fighter.objects->ClearObjects();
    fighter.hit_stop = 1;
    fighter.speed.y = 1;
    fighter.action_data[2] = 1;
    fighter.action_values[1] = 6;
    fighter.Update();
    const int caps[] = {2, 4, 4, 5};
    assert(fighter.action_data[2] == 2 && fighter.action_values[1] == caps[difficulty]);
    assert(fighter.action_values[0] == 8 + difficulty * 4 + caps[difficulty]);
    assert(fighter.action_values[2] == -caps[difficulty]);
    assert(fighter.objects->Active().size() == (difficulty >= 2 ? 6u : 3u));
    assert(fighter.objects->Active().front()->parameters[2] == 0);
    assert(fighter.objects->Active().back()->parameters[2] == (difficulty >= 2 ? 5 : 4));
    fighter.objects->ClearObjects();
    fighter.speed.y = -1;
    fighter.position.y = 99;
    fighter.Update();
    fighter.Update();
    assert(fighter.objects->Active().empty());
    assert(!fighter.sequence_time && !fighter.frame_time);
}

void TestPatchouliSpiral(int difficulty) {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    PreparePatchouli(fighter);
    g_Difficulty = difficulty;
    fighter.SetAction(720);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    const int count[] = {3, 5, 5, 7};
    const int angle = difficulty < 2 ? 180 : 540;
    const int interval = difficulty == 3 ? 40 : 60;
    assert(fighter.action_data[0] == 120 && fighter.action_data[1] == 300 + 60 * difficulty);
    assert(fighter.action_data[2] == interval && fighter.action_values[0] == count[difficulty]);
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 970);
    fighter.objects->ClearObjects();
    fighter.SetSequence(3);
    fighter.position.y = 150;
    fighter.Update();
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().back()->action == 910);
    assert(fighter.objects->Active().back()->parameters[3] == angle);
    fighter.sequence_time = interval;
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);
    assert(fighter.objects->Active().back()->parameters[3] == -angle);
}

void TestPatchouliUpdate() {
    const int difficulty = g_Difficulty;
    TestPatchouliTimers();
    TestPatchouliGuard();
    TestPatchouliApex();
    TestPatchouliFlight();
    for (int i = 0; i <= Character::kMaxSkillLevel; ++i) {
        TestPatchouliStoneRing(580, i);
        TestPatchouliStoneRing(581, i);
        for (int action = 545; action <= 548; ++action) {
            TestPatchouliShield(action, i);
        }
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    // The far ring has no initial limit for out-of-range levels in the original.
    TestPatchouliStoneRing(581, Character::kMaxSkillLevel + 1);
#endif
    TestPatchouliColumn(585, 1);
    TestPatchouliColumn(586, 4);
    TestPatchouliElements();
    TestPatchouliRing();
    TestPatchouliGroundColumn(520, 64, 128);
    TestPatchouliGroundColumn(520, 800, 800);
    TestPatchouliGroundColumn(521, 640, 640);
    TestPatchouliGroundColumn(521, 800, 1152);
    TestPatchouliArmor(590, 1, 180);
    TestPatchouliArmor(591, 4, 720);
    for (int i = 0; i < 4; ++i) {
        TestPatchouliOrbit(i);
        TestPatchouliSpiral(i);
    }
    g_Difficulty = difficulty;
}

} // namespace
