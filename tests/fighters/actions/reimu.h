#pragma once

namespace {

void TestReimu() {
    Setup setup(kReimu);
    Reimu fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 4.5f, -4.5f);
    CheckFlight(fighter, 217, 10, 95);
    CheckGroundAttack(fighter);

    EffectTrace effects;
    fighter.direction = -1;
    fighter.position.x = 130;
    fighter.position.y = 40;
    fighter.knockback.x = 8;
    fighter.knockback.y = 11;
    fighter.SetAction(70);
    assert(fighter.action_data[0] == -1 && fighter.speed.x == -8 && fighter.speed.y == 11);
    fighter.SetAction(77);
    assert(fighter.center_x == 0 && fighter.center_y == 85 && fighter.center.y == 85);
    fighter.action_data[0] = 1;
    fighter.SetAction(76);
    assert(fighter.action_data[0] == 2 && fighter.hit_stop == 5);
    assert(!fighter.speed.x && !fighter.speed.y && capture.sound == 22);
    assert(effects.calls == 7);
    effects.Check(fighter, 59, 180, 140, 1);

    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    fighter.SetAction(89);
    assert(fighter.entrance_effect_spawned && objects.size() == 1);
    assert(objects.front()->action == 951 && objects.front()->position.y == 40);
    fighter.SetAction(89);
    assert(objects.size() == 1 && effects.calls == 19);
    effects.Check(fighter, 58, 130, 0, -1);

    fighter.speed.x = 20;
    fighter.speed.y = -10;
    fighter.SetAction(527);
    assert(fighter.speed.x == 2 && fighter.speed.y == -1 && fighter.skill_index == 5);
    assert(objects.size() == 2 && objects.back()->action == 816);
    assert(objects.back()->parameters[2] == 8 && objects.back()->layer == -1);
    fighter.skill_levels[3] = 4;
    fighter.strike_immunity = 0;
    fighter.SetAction(561);
    assert(!fighter.strike_immunity);
    fighter.SetAction(560);
    assert(fighter.strike_immunity == 2);

    fighter.action_data[4] = 9;
    fighter.SetAction(610);
    assert(fighter.action_data[4] == 9 && fighter.pending_time_stop == 40);
    fighter.SetAction(609);
    assert(!fighter.action_data[4] && capture.sound == 23);
    effects.Check(fighter, 115, 106, 184, 1);

    BackgroundManager background;
    g_BackgroundManager = &background;
    fighter.auxiliary_textures.assign(7, 0);
    fighter.auxiliary_textures[6] = 222;
    fighter.story_card_captured = false;
    fighter.hp = 1;
    fighter.SetAction(760);
    assert(!captured_at_display && fighter.story_card_captured);
    assert(story_card_duration == -1 && fighter.hp == fighter.max_hp);
    assert(background.textures[0] == 222 && background.textures[1] == 222);
    g_BackgroundManager = 0;
}

} // namespace
