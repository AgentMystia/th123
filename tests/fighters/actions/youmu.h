#pragma once

namespace {

void TestYoumu() {
    for (int player = 0; player < 2; ++player) {
        Setup setup(kYoumu);
        setup.player_index = static_cast<char>(player);
        Youmu fighter(&setup);
        Prepare(fighter);
        assert(fighter.companion_spawned && fighter.objects->Active().size() == 1);
        const CharacterObject& companion = *fighter.objects->Active().front();
        assert(companion.action == 899 && companion.layer == -1);
        assert(companion.direction == fighter.direction);
        assert(companion.position.x == (player ? 1400 : -120));
        assert(companion.position.y == 100 && companion.parameters);
        for (int i = 0; i < 3; ++i) {
            assert(companion.parameters[i] == 0);
        }
        CheckMovement(fighter, 4, -4);
        CheckFlight(fighter, 217, 14.5f, 95);
        CheckGroundAttack(fighter);
        assert(fighter.current_pose.collision_limit == 1);

        // Only the first sample after a shared strike inherits the hit count.
        fighter.SetAction(546);
        assert(fighter.collision_limit == 3 && fighter.current_pose.collision_limit == 3);
        fighter.UpdateState();
        assert(fighter.poses.front().collision_limit == 3);
        assert(!fighter.current_pose.collision_limit && fighter.collision_limit == 3);
        fighter.SetAction(604);
        assert(fighter.collision_limit == 6 && fighter.current_pose.collision_limit == 6);
        fighter.SetAction(310);
        assert(fighter.collision_limit == 99 && fighter.current_pose.collision_limit == 6);

        fighter.skill_levels[1] = 0;
        fighter.SetAction(520);
        assert(!fighter.strike_immunity);
        fighter.skill_levels[1] = 1;
        fighter.SetAction(521);
        assert(fighter.strike_immunity == 2);
        fighter.skill_levels[5] = 1;
        fighter.SetAction(525);
        assert(fighter.sequence == 0 && fighter.duration == 5);
        fighter.skill_levels[5] = 2;
        fighter.SetAction(526);
        assert(fighter.sequence == 2 && fighter.duration == 7);

        MarkCounters(fighter);
        fighter.charging = 0;
        fighter.SetAction(400);
        assert(fighter.charging == 1);
        for (int i = 0; i < 5; ++i) {
            assert(fighter.action_data[i] == 0);
        }
        assert(fighter.objects->Active().size() == 1);
        assert(fighter.objects->Active().front() == &companion);

        fighter.companion_busy = true;
        fighter.companion_command = 8;
        fighter.companion_delay = 1;
        fighter.echo_time = 240;
        fighter.suppress_card_gain = 1;
        fighter.split_line_origin.x = 120;
        fighter.split_line_origin.y = 70;
        fighter.split_line_angle = 20;
        fighter.split_line_active = true;
        fighter.ResetRound();
        assert(!fighter.companion_busy && !fighter.companion_command && !fighter.companion_delay);
        assert(!fighter.echo_time && !fighter.suppress_card_gain);
        assert(!fighter.charging);
        assert(!fighter.split_line_active && !fighter.split_line_angle);
        assert(!fighter.split_line_origin.x && !fighter.split_line_origin.y);
        assert(fighter.companion_spawned && fighter.objects->Active().size() == 1);
        assert(fighter.objects->Active().front()->action == 899);
    }
}

} // namespace
