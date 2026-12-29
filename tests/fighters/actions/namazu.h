#pragma once

namespace {

void TestNamazu() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 4, -4);
    CheckFlight(fighter, 217, 9, 95);
    CheckGroundAttack(fighter);

    for (int id = 50; id <= 67; ++id) {
        fighter.knockback.x = 12;
        fighter.knockback.y = 10;
        fighter.rotation.z = 30;
        fighter.SetAction(static_cast<short>(id));
        assert(fighter.speed.x == -6 && fighter.speed.y == 6 && fighter.gravity.y == 0.2f);
        assert(!fighter.knockback.x && !fighter.knockback.y && !fighter.rotation.z);
        assert(fighter.clamp_horizontal && fighter.clamp_vertical);
    }

    for (int sign = -1; sign <= 1; ++sign) {
        fighter.knockback.x = -5.0f * sign;
        fighter.knockback.y = 7;
        fighter.rotation.z = 10;
        fighter.SetAction(70);
        assert(fighter.speed.x == 5 * sign && fighter.speed.y == 3.5f);
        assert(fighter.action_data[0] == sign && !fighter.rotation.z);
        fighter.SetAction(89);
        assert(fighter.speed.x == 5 * sign && fighter.action_data[0] == sign);
    }
    fighter.speed.x = 5;
    fighter.speed.y = -15;
    fighter.SetAction(507);
    assert(fighter.speed.x == 1 && fighter.speed.y == -3);
    assert(fighter.skill_index == 4 && fighter.collision == AttackObject::kHitContact);
}

} // namespace
