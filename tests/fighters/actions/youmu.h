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
        fighter.SetAction(400);
        for (int i = 0; i < 5; ++i) {
            assert(fighter.action_data[i] == 0);
        }
        assert(fighter.objects->Active().size() == 1);
        assert(fighter.objects->Active().front() == &companion);

        fighter.ResetRound();
        assert(fighter.companion_spawned && fighter.objects->Active().size() == 1);
        assert(fighter.objects->Active().front()->action == 899);
    }
}

} // namespace
