#pragma once

namespace {

void TestPatchouli() {
    Setup setup(kPatchouli);
    Patchouli fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 4, -4);
    CheckFlight(fighter, 217, 9, 95);
    CheckFlight(fighter, Character::kFlight, 9, 0);
    CheckGroundAttack(fighter);
    fighter.skill_levels[12] = 1;
    fighter.SetAction(550);
    assert(fighter.skill_index == 12 && !fighter.strike_immunity);
    fighter.skill_levels[12] = 2;
    fighter.SetAction(551);
    assert(fighter.strike_immunity == 3);
    fighter.speed.x = 20;
    fighter.speed.y = -10;
    fighter.SetAction(547);
    assert(fighter.skill_index == 6 && fighter.speed.x == 2 && fighter.speed.y == -1);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& shot = *fighter.objects->Active().front();
    assert(shot.action == 821 && shot.layer == -1 && shot.parameters[2] == 10);

    fighter.speed.x = 7;
    fighter.position.y = 1;
    fighter.SetAction(721);
    assert(fighter.speed.x == 7);
    fighter.position.y = 0;
    fighter.SetAction(721);
    assert(!fighter.speed.x);

    BackgroundManager background;
    g_BackgroundManager = &background;
    fighter.auxiliary_textures.assign(3, 0);
    fighter.auxiliary_textures[2] = 222;
    fighter.counters[4] = 33;
    fighter.hp = 1;
    fighter.SetAction(730);
    assert(captured_at_display && story_card_duration == -1 && fighter.hp == fighter.max_hp);
    assert(fighter.background_index == 2 && fighter.background_time == -1);
    assert(background.textures[0] == 222 && background.textures[1] == 222);
    assert(fighter.counters[3] == 1 && fighter.counters[4] == 0);
    assert(capture.sound == 23);
    g_BackgroundManager = 0;
}

} // namespace
